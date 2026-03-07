#pragma once
#include <TFT_eSPI.h>
#include "../data/nws_client.h"
#include "../data/alert_manager.h"
#include "palette.h"

void drawCurrentView(TFT_eSPI& tft, const CurrentConditions& cond,
                     const Palette& pal, AlertSeverity alertLevel, bool celsius);
