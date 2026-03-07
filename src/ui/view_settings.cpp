#include "view_settings.h"

static const char* windUnitLabels[] = {"mph", "km/h", "knots"};

void drawSettingsView(TFT_eSPI& tft, const Settings& settings,
                      const SettingsUI& ui, const Palette& pal) {
    tft.fillScreen(pal.bg);

    // Header
    tft.fillRect(0, 0, 320, 20, pal.headerBg);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(pal.text, pal.headerBg);
    tft.drawString("SETTINGS", 160, 10, 2);

    tft.setTextDatum(TL_DATUM);

    struct Row {
        const char* label;
        String value;
    };

    Row rows[SettingsUI::ROW_COUNT] = {
        {"Temperature", settings.useCelsius ? "Celsius" : "Fahrenheit"},
        {"Wind Units",  windUnitLabels[settings.windUnits % 3]},
        {"Warnings",    settings.showWarnings ? "ON" : "OFF"},
        {"Watches",     settings.showWatches ? "ON" : "OFF"},
        {"Advisories",  settings.showAdvisories ? "ON" : "OFF"},
    };

    for (int i = 0; i < SettingsUI::ROW_COUNT; i++) {
        int y = 30 + i * 40;

        // Highlight selected
        if (i == ui.selectedRow) {
            tft.fillRect(0, y, 320, 36, pal.headerBg);
        }

        uint16_t bgCol = (i == ui.selectedRow) ? pal.headerBg : pal.bg;
        tft.setTextColor(pal.text, bgCol);
        tft.drawString(rows[i].label, 10, y + 8, 2);

        tft.setTextColor(pal.accent, bgCol);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(rows[i].value, 310, y + 8, 2);
        tft.setTextDatum(TL_DATUM);
    }

    // Footer hint
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(pal.textDim, pal.bg);
    tft.drawString("L:select  R:change  Hold R:exit", 160, 228, 1);
}

void settingsHandleTouch(Settings& settings, SettingsUI& ui, bool leftHalf) {
    if (leftHalf) {
        // Move selection down
        ui.selectedRow = (ui.selectedRow + 1) % SettingsUI::ROW_COUNT;
    } else {
        // Toggle current setting
        switch (ui.selectedRow) {
            case 0: settings.useCelsius = !settings.useCelsius; break;
            case 1: settings.windUnits = (settings.windUnits + 1) % 3; break;
            case 2: settings.showWarnings = !settings.showWarnings; break;
            case 3: settings.showWatches = !settings.showWatches; break;
            case 4: settings.showAdvisories = !settings.showAdvisories; break;
        }
    }
}
