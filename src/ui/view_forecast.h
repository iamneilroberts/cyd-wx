#pragma once
#include <TFT_eSPI.h>
#include "../data/nws_client.h"
#include "palette.h"

void drawForecastView(TFT_eSPI& tft, const Forecast& fc, const Palette& pal, bool celsius);
