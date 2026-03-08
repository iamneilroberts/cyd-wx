#include "view_current.h"
#include "icons.h"

static float toDisplayTemp(float tempF, bool celsius) {
    return celsius ? (tempF - 32.0f) * 5.0f / 9.0f : tempF;
}

void drawCurrentView(TFT_eSPI& tft, const CurrentConditions& cond,
                     const Palette& pal, AlertSeverity alertLevel, bool celsius) {
    tft.fillScreen(pal.bg);

    if (!cond.valid) {
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(pal.textDim, pal.bg);
        tft.drawString("Waiting for data...", 160, 120, 2);
        return;
    }

    // Alert indicator dot (top-right)
    if (alertLevel == ALERT_WARNING) {
        tft.fillCircle(308, 8, 6, pal.alertWarning);
    } else if (alertLevel == ALERT_WATCH) {
        tft.fillCircle(308, 8, 6, pal.alertWatch);
    } else if (alertLevel == ALERT_ADVISORY) {
        tft.fillCircle(308, 8, 4, pal.alertAdvisory);
    }

    // Weather icon (left side)
    WeatherIcon icon = iconFromNWSUrl(cond.icon);
    drawWeatherIcon(tft, 50, 60, 48, icon, pal.accent);

    // Temperature (large, right of icon)
    char buf[16];
    float dispTemp = toDisplayTemp(cond.temperature, celsius);
    snprintf(buf, sizeof(buf), "%.0f", dispTemp);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(pal.text, pal.bg);
    tft.drawString(buf, 100, 20, 6);  // font 6: large numeric
    // Degree + unit
    int tw = tft.textWidth(buf, 6);
    snprintf(buf, sizeof(buf), "%c", celsius ? 'C' : 'F');
    tft.drawString(buf, 100 + tw + 2, 20, 4);

    // Temperature trend arrow
    if (cond.trend == TREND_RISING) {
        tft.setTextColor(pal.alertWarning, pal.bg);
        tft.drawString("^", 280, 30, 4);
    } else if (cond.trend == TREND_FALLING) {
        tft.setTextColor(pal.precip, pal.bg);
        tft.drawString("v", 280, 30, 4);
    } else if (cond.trend == TREND_STEADY) {
        tft.setTextColor(pal.textDim, pal.bg);
        tft.drawString("-", 280, 30, 4);
    }

    // Feels like
    float dispFeels = toDisplayTemp(cond.feelsLike, celsius);
    snprintf(buf, sizeof(buf), "Feels %.0f%c", dispFeels, celsius ? 'C' : 'F');
    tft.setTextColor(pal.textDim, pal.bg);
    tft.drawString(buf, 100, 85, 2);

    // Conditions text (below temp area)
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(pal.accent, pal.bg);
    String desc = cond.description;
    if (desc.length() > 30) desc = desc.substring(0, 30);
    tft.drawString(desc, 160, 115, 2);

    // Divider
    tft.drawFastHLine(10, 132, 300, pal.divider);

    // Bottom stats row
    int y = 145;
    tft.setTextDatum(TL_DATUM);

    // Humidity (color-coded: green=comfortable, yellow=humid, red=oppressive)
    uint16_t humColor;
    if (cond.humidity <= 40)       humColor = 0x07E0; // green — dry/comfortable
    else if (cond.humidity <= 60)  humColor = pal.accent; // cyan — normal
    else if (cond.humidity <= 75)  humColor = 0xFFE0; // yellow — humid
    else                           humColor = 0xFBE0; // orange — oppressive
    tft.setTextColor(humColor, pal.bg);
    snprintf(buf, sizeof(buf), "Hum: %d%%", cond.humidity);
    tft.drawString(buf, 10, y, 2);

    // Wind
    tft.setTextColor(pal.wind, pal.bg);
    snprintf(buf, sizeof(buf), "Wind: %.0f %s", cond.windSpeed, cond.windDirection.c_str());
    tft.drawString(buf, 10, y + 22, 2);

    // Pressure
    tft.setTextColor(pal.pressure, pal.bg);
    snprintf(buf, sizeof(buf), "%.2f inHg", cond.pressure);
    tft.drawString(buf, 10, y + 44, 2);

    // Right column labels
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(pal.textDim, pal.bg);
    snprintf(buf, sizeof(buf), "%.0f mph", cond.windSpeed);
    tft.drawString(buf, 310, y + 22, 2);
}
