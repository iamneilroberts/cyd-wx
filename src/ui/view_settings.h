#pragma once
#include <TFT_eSPI.h>
#include "../data/storage.h"
#include "palette.h"

struct SettingsUI {
    int selectedRow = 0;
    static const int ROW_COUNT = 5;
};

void drawSettingsView(TFT_eSPI& tft, const Settings& settings,
                      const SettingsUI& ui, const Palette& pal);
void settingsHandleTouch(Settings& settings, SettingsUI& ui, bool leftHalf);
