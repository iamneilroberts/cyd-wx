#include "view_forecast.h"
#include "icons.h"

static int toDispTemp(int tempF, bool celsius) {
    return celsius ? (int)((tempF - 32) * 5.0f / 9.0f) : tempF;
}

void drawForecastView(TFT_eSPI& tft, const Forecast& fc, const Palette& pal, bool celsius) {
    tft.fillScreen(pal.bg);

    if (!fc.valid || fc.count == 0) {
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(pal.textDim, pal.bg);
        tft.drawString("Waiting for forecast...", 160, 120, 2);
        return;
    }

    // --- Left side: Today detail (0..159) ---
    tft.fillRect(0, 0, 156, 18, pal.headerBg);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(pal.text, pal.headerBg);
    tft.drawString("Today", 4, 2, 2);

    const ForecastPeriod& today = fc.periods[0];
    char buf[48];

    // Icon
    WeatherIcon icon = iconFromNWSUrl(today.icon);
    drawWeatherIcon(tft, 30, 50, 32, icon, pal.accent);

    // High/Low
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(pal.tempHigh, pal.bg);
    int high = toDispTemp(today.temperature, celsius);

    // Find tonight for low
    int low = high;
    for (int i = 1; i < fc.count && i < 3; i++) {
        if (!fc.periods[i].isDaytime) {
            low = toDispTemp(fc.periods[i].temperature, celsius);
            break;
        }
    }

    snprintf(buf, sizeof(buf), "%d", high);
    tft.drawString(buf, 70, 30, 4);
    tft.setTextColor(pal.tempLow, pal.bg);
    snprintf(buf, sizeof(buf), "%d", low);
    tft.drawString(buf, 110, 30, 4);

    // Forecast text
    tft.setTextColor(pal.text, pal.bg);
    String shortFc = today.shortForecast;
    if (shortFc.length() > 18) shortFc = shortFc.substring(0, 18);
    tft.drawString(shortFc, 4, 72, 2);

    // Precip
    tft.setTextColor(pal.precip, pal.bg);
    snprintf(buf, sizeof(buf), "Precip: %d%%", today.precipChance);
    tft.drawString(buf, 4, 88, 2);

    // Wind
    tft.setTextColor(pal.wind, pal.bg);
    snprintf(buf, sizeof(buf), "Wind: %s %s", today.windSpeed.c_str(), today.windDirection.c_str());
    if (strlen(buf) > 20) buf[20] = 0;
    tft.drawString(buf, 4, 108, 2);

    // --- Divider ---
    tft.drawFastVLine(158, 0, 240, pal.divider);

    // --- Right side: 5-day summary (160..319) ---
    tft.fillRect(160, 0, 160, 18, pal.headerBg);
    tft.setTextColor(pal.text, pal.headerBg);
    tft.drawString("5-Day", 164, 2, 2);

    int y = 22;
    int dayCount = 0;
    for (int i = 0; i < fc.count && dayCount < 5; i++) {
        if (!fc.periods[i].isDaytime) continue;

        const ForecastPeriod& p = fc.periods[i];
        int rowY = y + dayCount * 42;

        // Day name (3-letter abbreviation)
        String dayName = p.name;
        if (dayName == "Today") dayName = "Tod";
        else if (dayName.length() > 3) dayName = dayName.substring(0, 3);
        tft.setTextColor(pal.text, pal.bg);
        tft.setTextDatum(TL_DATUM);
        tft.drawString(dayName, 164, rowY, 2);

        // Small icon
        WeatherIcon di = iconFromNWSUrl(p.icon);
        drawSmallIcon(tft, 210, rowY + 6, di, pal.accent);

        // High temp
        tft.setTextColor(pal.tempHigh, pal.bg);
        snprintf(buf, sizeof(buf), "%d", toDispTemp(p.temperature, celsius));
        tft.drawString(buf, 228, rowY, 2);

        // Low temp (next period)
        if (i + 1 < fc.count && !fc.periods[i + 1].isDaytime) {
            tft.setTextColor(pal.tempLow, pal.bg);
            snprintf(buf, sizeof(buf), "%d", toDispTemp(fc.periods[i + 1].temperature, celsius));
            tft.drawString(buf, 260, rowY, 2);
        }

        // Precip %
        if (p.precipChance > 0) {
            tft.setTextColor(pal.precip, pal.bg);
            snprintf(buf, sizeof(buf), "%d%%", p.precipChance);
            tft.drawString(buf, 290, rowY, 2);
        }

        // Row divider
        if (dayCount < 4) {
            tft.drawFastHLine(162, rowY + 38, 154, pal.divider);
        }

        dayCount++;
    }
}
