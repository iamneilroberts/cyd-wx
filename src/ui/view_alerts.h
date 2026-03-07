#pragma once
#include <TFT_eSPI.h>
#include "../data/alert_manager.h"
#include "palette.h"

void drawAlertsView(TFT_eSPI& tft, const AlertManager& alerts, const Palette& pal);
