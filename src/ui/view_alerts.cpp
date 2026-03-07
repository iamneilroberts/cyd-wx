#include "view_alerts.h"

static uint16_t severityColor(AlertSeverity sev, const Palette& pal) {
    switch (sev) {
        case ALERT_WARNING:  return pal.alertWarning;
        case ALERT_WATCH:    return pal.alertWatch;
        case ALERT_ADVISORY: return pal.alertAdvisory;
        default:             return pal.textDim;
    }
}

void drawAlertsView(TFT_eSPI& tft, const AlertManager& alerts, const Palette& pal) {
    tft.fillScreen(pal.bg);

    // Header
    tft.fillRect(0, 0, 320, 20, pal.alertWarning);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, pal.alertWarning);
    tft.drawString("WEATHER ALERTS", 160, 10, 2);

    if (!alerts.hasAlerts()) {
        tft.setTextColor(pal.textDim, pal.bg);
        tft.drawString("No active alerts", 160, 120, 2);
        return;
    }

    int y = 28;
    for (int i = 0; i < alerts.count() && i < 4; i++) {
        const WeatherAlert& a = alerts.getAlert(i);
        uint16_t col = severityColor(a.severity, pal);

        // Severity bar
        tft.fillRect(0, y, 4, 48, col);

        // Event name
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(col, pal.bg);
        String evt = a.event;
        if (evt.length() > 35) evt = evt.substring(0, 35);
        tft.drawString(evt, 10, y + 2, 2);

        // Headline (truncated to fit)
        tft.setTextColor(pal.text, pal.bg);
        String hl = a.headline;
        if (hl.length() > 50) hl = hl.substring(0, 50);
        tft.drawString(hl, 10, y + 20, 1);

        // Second line of headline if needed
        if (a.headline.length() > 50) {
            String hl2 = a.headline.substring(50);
            if (hl2.length() > 50) hl2 = hl2.substring(0, 50);
            tft.drawString(hl2, 10, y + 32, 1);
        }

        y += 52;
        if (i < alerts.count() - 1 && i < 3) {
            tft.drawFastHLine(8, y - 2, 304, pal.divider);
        }
    }

    // More indicator
    if (alerts.count() > 4) {
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(pal.textDim, pal.bg);
        char buf[16];
        snprintf(buf, sizeof(buf), "+%d more", alerts.count() - 4);
        tft.drawString(buf, 160, 228, 1);
    }
}
