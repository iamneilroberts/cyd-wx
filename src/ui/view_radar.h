#pragma once
#include <TFT_eSPI.h>
#include "../data/radar_client.h"
#include "palette.h"

void drawRadarView(TFT_eSPI& tft, const RadarClient& radar, const Palette& pal, int zoom = 7);
