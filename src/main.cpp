#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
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

// Touch on separate SPI bus (CYD: MOSI=32, MISO=39, CLK=25, CS=33, IRQ=36)
#define TOUCH_SPI_MOSI 32
#define TOUCH_SPI_MISO 39
#define TOUCH_SPI_CLK  25
#define TOUCH_SPI_CS   33
#define TOUCH_IRQ      36
XPT2046_Touchscreen ts(TOUCH_SPI_CS, TOUCH_IRQ);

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
int radarZoom = 7;  // 6=regional, 7=local (max for RainViewer)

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
            drawRadarView(tft, radar, pal, radarZoom);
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

    static unsigned long lastHeapLog = 0;
    if (now - lastHeapLog >= 5000) {
        Serial.printf("Heap: %u free, %u min\n", ESP.getFreeHeap(), ESP.getMinFreeHeap());
        lastHeapLog = now;
    }

    if (!gridResolved) {
        static unsigned long lastGridAttempt = 0;
        if (now - lastGridAttempt < 30000 && lastGridAttempt != 0) return;
        lastGridAttempt = now;
        Serial.println("Resolving NWS gridpoint...");
        if (nws.resolveGridpoint(HOME_LAT, HOME_LON)) {
            gridResolved = true;
            force = true;
        } else {
            Serial.println("Gridpoint resolve failed, retry in 30s");
            return;
        }
    }

    if (force || now - lastCurrentFetch >= REFRESH_CURRENT) {
        Serial.printf("Fetch current... heap: %u\n", ESP.getFreeHeap());
        nws.fetchCurrentConditions();
        lastCurrentFetch = now;
        needsRedraw = true;
        yield();
    }

    if (force || now - lastForecastFetch >= REFRESH_FORECAST) {
        Serial.printf("Fetch forecast... heap: %u\n", ESP.getFreeHeap());
        nws.fetchForecast();
        lastForecastFetch = now;
        needsRedraw = true;
        yield();
    }

    if (force || now - lastAlertFetch >= REFRESH_ALERTS) {
        Serial.printf("Fetch alerts... heap: %u\n", ESP.getFreeHeap());
        alerts.fetchAlerts(HOME_LAT, HOME_LON);
        lastAlertFetch = now;
        needsRedraw = true;
        yield();
    }

    if (force || now - lastRadarFetch >= REFRESH_RADAR) {
        Serial.printf("Fetch radar... heap: %u\n", ESP.getFreeHeap());
        radar.fetchTile(HOME_LAT, HOME_LON, radarZoom);
        lastRadarFetch = now;
        needsRedraw = true;
    }
}

void handleTouch() {
    bool pressed = ts.touched();
    int tx = 0;

    if (pressed) {
        TS_Point p = ts.getPoint();
        // Map touch coordinates to screen (320x240 landscape)
        tx = map(p.x, 200, 3800, 0, 320);
    }

    // Periodic touch debug
    static unsigned long lastTouchDebug = 0;
    if (millis() - lastTouchDebug >= 2000) {
        lastTouchDebug = millis();
        Serial.printf("Touch poll: pressed=%d tx=%d\n", pressed, tx);
    }

    if (pressed && !touchActive) {
        // Touch start
        touchActive = true;
        touchStart = millis();
        touchX = tx;
        lastTouchTime = millis();
        autoCycleActive = false;
        Serial.printf("Touch start: x=%d view=%d\n", tx, currentView);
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
            // Short tap: zoom on radar, navigate on other views
            if (currentView == VIEW_RADAR) {
                if (leftHalf && radarZoom > 6) {
                    radarZoom--;
                    lastRadarFetch = 0; // force refetch next loop
                    needsRedraw = true;
                } else if (!leftHalf && radarZoom < 7) {
                    radarZoom++;
                    lastRadarFetch = 0; // force refetch next loop
                    needsRedraw = true;
                } else {
                    // At zoom limit — navigate to adjacent view
                    if (leftHalf) {
                        currentView = prevView(currentView);
                    } else {
                        currentView = nextView(currentView);
                    }
                    needsRedraw = true;
                }
            } else {
                if (leftHalf) {
                    currentView = prevView(currentView);
                } else {
                    currentView = nextView(currentView);
                }
                needsRedraw = true;
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    setenv("TZ", "CST6CDT,M3.2.0,M11.1.0", 1);
    tzset();

    // Extend watchdog timeout (default 5s too short during TLS + render)
    esp_task_wdt_config_t wdt_config = {
        .timeout_ms = 30000,
        .idle_core_mask = 0x03,
        .trigger_panic = true
    };
    esp_task_wdt_reconfigure(&wdt_config);

    // Backlight
    ledcAttach(TFT_BL_PIN, 5000, 8);
    ledcWrite(TFT_BL_PIN, 255);

    tft.init();
    tft.setRotation(1); // landscape 320x240

    // Init touch on VSPI (separate from display on HSPI)
    SPI.begin(TOUCH_SPI_CLK, TOUCH_SPI_MISO, TOUCH_SPI_MOSI, TOUCH_SPI_CS);
    ts.begin();
    ts.setRotation(1);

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
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500);
        attempts++;
        if (attempts == 20) {
            // Radio recycle halfway through
            Serial.println("WiFi retry - recycling radio");
            WiFi.disconnect(false);
            WiFi.mode(WIFI_OFF);
            delay(500);
            WiFi.mode(WIFI_STA);
            WiFi.begin(WIFI_SSID, WIFI_PASS);
        }
    }

    if (WiFi.status() == WL_CONNECTED) {
        tft.fillRect(0, 170, 320, 30, TFT_BLACK);
        tft.setTextColor(TFT_GREEN, TFT_BLACK);
        tft.drawString("Connected!", 160, 180, 2);
        Serial.printf("WiFi connected, IP: %s\n", WiFi.localIP().toString().c_str());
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

    // Reconnect WiFi if dropped (auto-reconnect handles it, just skip fetches)
    if (WiFi.status() != WL_CONNECTED) {
        static unsigned long lastReconnect = 0;
        if (now - lastReconnect > 10000) {
            Serial.println("WiFi lost, recycling radio...");
            WiFi.disconnect(false);
            WiFi.mode(WIFI_OFF);
            delay(500);
            WiFi.mode(WIFI_STA);
            WiFi.begin(WIFI_SSID, WIFI_PASS);
            lastReconnect = now;
        }
        delay(100);
        return;
    }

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

    // Redraw before fetch so UI updates are visible immediately
    if (needsRedraw) {
        Serial.printf("Drawing view %d...\n", currentView);
        yield();
        drawCurrentViewScreen();
        yield();
        Serial.println("Draw done");
        needsRedraw = false;
    }

    // Fetch data on schedule (may block during HTTP)
    fetchData();

    // Flashing warning border needs periodic redraw
    if (alerts.maxSeverity() == ALERT_WARNING && currentView != VIEW_SETTINGS) {
        static unsigned long lastFlash = 0;
        if (now - lastFlash >= 500) {
            lastFlash = now;
            needsRedraw = true;
        }
    }

    delay(100); // ~10Hz loop, feeds WDT
}
