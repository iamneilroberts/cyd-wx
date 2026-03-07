#pragma once
#include <TFT_eSPI.h>

enum WeatherIcon {
    ICON_SUNNY,
    ICON_PARTLY_CLOUDY,
    ICON_CLOUDY,
    ICON_RAIN,
    ICON_STORM,
    ICON_SNOW,
    ICON_FOG,
    ICON_WIND,
    ICON_NIGHT_CLEAR,
    ICON_UNKNOWN
};

WeatherIcon iconFromNWSUrl(const String& iconUrl);
void drawWeatherIcon(TFT_eSPI& tft, int x, int y, int size, WeatherIcon icon, uint16_t color);
void drawSmallIcon(TFT_eSPI& tft, int x, int y, WeatherIcon icon, uint16_t color);
