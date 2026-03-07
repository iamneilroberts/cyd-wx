#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include "config.h"
#include "data/nws_client.h"
#include "data/alert_manager.h"
#include "data/radar_client.h"
#include "data/storage.h"
#include "ui/palette.h"
#include "ui/view_current.h"
#include "ui/view_forecast.h"
#include "ui/view_radar.h"
#include "ui/view_alerts.h"
#include "ui/view_settings.h"

TFT_eSPI tft = TFT_eSPI();

NWSClient nws;
AlertManager alerts;
RadarClient radar;
Storage storage;
Settings settings;
SettingsUI settingsUI;

enum View { VIEW_CURRENT, VIEW_FORECAST, VIEW_RADAR, VIEW_ALERTS, VIEW_SETTINGS };
View currentView = VIEW_CURRENT;
bool inSettings = false;

// Timers
unsigned long lastCurrentFetch = 0;
unsigned long lastForecastFetch = 0;
unsigned long lastRadarFetch = 0;
unsigned long lastAlertFetch = 0;
unsigned long lastViewCycle = 0;
unsigned long lastTouchTime = 0;
bool autoCycleActive = true;

// Touch state
bool touchActive = false;
unsigned long touchStart = 0;
int touchX = 0;

bool gridResolved = false;
bool needsRedraw = true;

const Palette& currentPalette() {
    return settings.nightMode ? NIGHT_PALETTE : DAY_PALETTE;
}

// View cycle order (alerts injected when active)
View nextView(View v) {
    switch (v) {
        case VIEW_CURRENT:  return VIEW_FORECAST;
        case VIEW_FORECAST: return VIEW_RADAR;
        case VIEW_RADAR:
            if (alerts.hasAlerts()) return VIEW_ALERTS;
            return VIEW_CURRENT;
        case VIEW_ALERTS:   return VIEW_CURRENT;
        default:            return VIEW_CURRENT;
    }
}

View prevView(View v) {
    switch (v) {
        case VIEW_CURRENT:
            if (alerts.hasAlerts()) return VIEW_ALERTS;
            return VIEW_RADAR;
        case VIEW_FORECAST: return VIEW_CURRENT;
        case VIEW_RADAR:    return VIEW_FORECAST;
        case VIEW_ALERTS:   return VIEW_RADAR;
        default:            return VIEW_CURRENT;
    }
}

void drawCurrentViewScreen() {
    const Palette& pal = currentPalette();
    switch (currentView) {
        case VIEW_CURRENT:
            drawCurrentView(tft, nws.getCurrent(), pal, alerts.maxSeverity(), settings.useCelsius);
            break;
        case VIEW_FORECAST:
            drawForecastView(tft, nws.getForecast(), pal, settings.useCelsius);
            break;
        case VIEW_RADAR:
            drawRadarView(tft, radar, pal);
            break;
        case VIEW_ALERTS:
            drawAlertsView(tft, alerts, pal);
            break;
        case VIEW_SETTINGS:
            drawSettingsView(tft, settings, settingsUI, pal);
            break;
    }

    // Warning border overlay (on non-settings views)
    if (currentView != VIEW_SETTINGS && alerts.maxSeverity() == ALERT_WARNING) {
        uint16_t col = currentPalette().alertWarning;
        // Flash: only draw border on even half-seconds
        if ((millis() / 500) % 2 == 0) {
            tft.drawRect(0, 0, 320, 240, col);
            tft.drawRect(1, 1, 318, 238, col);
        }
    }

    // Watch banner (on non-alert, non-settings views)
    if (currentView != VIEW_ALERTS && currentView != VIEW_SETTINGS &&
        alerts.maxSeverity() == ALERT_WATCH) {
        const Palette& pal = currentPalette();
        tft.fillRect(0, 0, 320, 16, pal.alertWatch);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(TFT_BLACK, pal.alertWatch);
        if (alerts.count() > 0) {
            String txt = alerts.getAlert(0).event;
            if (txt.length() > 40) txt = txt.substring(0, 40);
            tft.drawString(txt, 160, 8, 1);
        }
    }
}

void fetchData(bool force = false) {
    unsigned long now = millis();

    if (!gridResolved) {
        Serial.println("Resolving NWS gridpoint...");
        if (nws.resolveGridpoint(HOME_LAT, HOME_LON)) {
            gridResolved = true;
            force = true; // fetch everything on first resolve
        } else {
            return;
        }
    }

    if (force || now - lastCurrentFetch >= REFRESH_CURRENT) {
        nws.fetchCurrentConditions();
        lastCurrentFetch = now;
        needsRedraw = true;
    }

    if (force || now - lastForecastFetch >= REFRESH_FORECAST) {
        nws.fetchForecast();
        lastForecastFetch = now;
        needsRedraw = true;
    }

    if (force || now - lastAlertFetch >= REFRESH_ALERTS) {
        alerts.fetchAlerts(HOME_LAT, HOME_LON);
        lastAlertFetch = now;
        needsRedraw = true;
    }

    if (force || now - lastRadarFetch >= REFRESH_RADAR) {
        radar.fetchTile(HOME_LAT, HOME_LON);
        lastRadarFetch = now;
        needsRedraw = true;
    }
}

void handleTouch() {
    uint16_t tx, ty;
    bool pressed = tft.getTouch(&tx, &ty);

    if (pressed && !touchActive) {
        // Touch start
        touchActive = true;
        touchStart = millis();
        touchX = tx;
        lastTouchTime = millis();
        autoCycleActive = false;
    }

    if (!pressed && touchActive) {
        // Touch release
        touchActive = false;
        unsigned long duration = millis() - touchStart;
        bool leftHalf = (touchX < 160);

        if (inSettings) {
            if (duration >= LONG_PRESS_MS && !leftHalf) {
                // Long press right: exit settings
                inSettings = false;
                currentView = VIEW_CURRENT;
                storage.save(settings);
                needsRedraw = true;
            } else {
                // Tap in settings
                settingsHandleTouch(settings, settingsUI, leftHalf);
                needsRedraw = true;
            }
            return;
        }

        if (duration >= LONG_PRESS_MS) {
            if (leftHalf) {
                // Long press left: toggle night mode
                settings.nightMode = !settings.nightMode;
                ledcWrite(TFT_BL_PIN, settings.nightMode ? 80 : settings.brightness);
                storage.save(settings);
                needsRedraw = true;
            } else {
                // Long press right: enter settings
                inSettings = true;
                currentView = VIEW_SETTINGS;
                needsRedraw = true;
            }
        } else {
            // Short tap: navigate views
            if (leftHalf) {
                currentView = prevView(currentView);
            } else {
                currentView = nextView(currentView);
            }
            needsRedraw = true;
        }
    }
}

void setup() {
    Serial.begin(115200);

    // Backlight
    ledcAttach(TFT_BL_PIN, 5000, 8);
    ledcWrite(TFT_BL_PIN, 255);

    tft.init();
    tft.setRotation(1); // landscape 320x240

    // Touch calibration for CYD (typical values, may need adjustment)
    uint16_t calData[5] = {300, 3600, 300, 3600, 1};
    tft.setTouch(calData);

    tft.fillScreen(TFT_BLACK);

    // Splash
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("CYD-WX", 160, 100, 4);
    tft.drawString("Weather Display", 160, 140, 2);

    // Load settings
    storage.begin();
    storage.load(settings);
    ledcWrite(TFT_BL_PIN, settings.nightMode ? 80 : settings.brightness);

    // Connect WiFi
    tft.drawString("Connecting...", 160, 180, 2);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        tft.fillRect(0, 170, 320, 30, TFT_BLACK);
        tft.setTextColor(TFT_GREEN, TFT_BLACK);
        tft.drawString("Connected!", 160, 180, 2);
        delay(1000);

        // Initial data fetch
        fetchData(true);
    } else {
        tft.fillRect(0, 170, 320, 30, TFT_BLACK);
        tft.setTextColor(TFT_RED, TFT_BLACK);
        tft.drawString("WiFi Failed - retrying...", 160, 180, 2);
    }

    lastViewCycle = millis();
    needsRedraw = true;
}

void loop() {
    unsigned long now = millis();

    // Reconnect WiFi if dropped
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.reconnect();
        delay(5000);
        return;
    }

    // Fetch data on schedule
    fetchData();

    // Handle touch
    handleTouch();

    // Resume auto-cycle after touch timeout
    if (!autoCycleActive && (now - lastTouchTime >= TOUCH_TIMEOUT_MS)) {
        autoCycleActive = true;
    }

    // Auto-cycle views
    if (autoCycleActive && !inSettings && (now - lastViewCycle >= VIEW_CYCLE_MS)) {
        currentView = nextView(currentView);
        lastViewCycle = now;
        needsRedraw = true;
    }

    // Redraw if needed
    if (needsRedraw) {
        drawCurrentViewScreen();
        needsRedraw = false;
    }

    // Flashing warning border needs periodic redraw
    if (alerts.maxSeverity() == ALERT_WARNING && currentView != VIEW_SETTINGS) {
        static unsigned long lastFlash = 0;
        if (now - lastFlash >= 500) {
            lastFlash = now;
            needsRedraw = true;
        }
    }

    delay(50); // ~20Hz loop
}
