#include "icons.h"

// Natural icon colors
#define SUN_COLOR    0xFEA0  // warm yellow
#define CLOUD_COLOR  0x9CF3  // medium gray
#define RAIN_COLOR   0x04BF  // blue
#define SNOW_COLOR   TFT_WHITE
#define MOON_COLOR   0xF7BE  // pale yellow
#define BOLT_COLOR   TFT_YELLOW

WeatherIcon iconFromNWSUrl(const String& url) {
    // NWS icon URLs contain condition keywords like:
    // /icons/land/day/skc, /icons/land/night/few, etc.
    if (url.indexOf("/tsra") >= 0 || url.indexOf("/thunder") >= 0) return ICON_STORM;
    if (url.indexOf("/snow") >= 0 || url.indexOf("/blizzard") >= 0) return ICON_SNOW;
    if (url.indexOf("/rain") >= 0 || url.indexOf("/shower") >= 0) return ICON_RAIN;
    if (url.indexOf("/fog") >= 0 || url.indexOf("/haze") >= 0) return ICON_FOG;
    if (url.indexOf("/wind") >= 0) return ICON_WIND;
    if (url.indexOf("/ovc") >= 0 || url.indexOf("/bkn") >= 0) return ICON_CLOUDY;
    if (url.indexOf("/sct") >= 0 || url.indexOf("/few") >= 0) {
        if (url.indexOf("/night/") >= 0) return ICON_NIGHT_CLEAR;
        return ICON_PARTLY_CLOUDY;
    }
    if (url.indexOf("/skc") >= 0) {
        if (url.indexOf("/night/") >= 0) return ICON_NIGHT_CLEAR;
        return ICON_SUNNY;
    }
    return ICON_UNKNOWN;
}

// Draw sun: filled circle with rays
static void drawSun(TFT_eSPI& tft, int cx, int cy, int r) {
    tft.fillCircle(cx, cy, r, SUN_COLOR);
    for (int i = 0; i < 8; i++) {
        float angle = i * PI / 4.0f;
        int x1 = cx + cos(angle) * (r + 3);
        int y1 = cy + sin(angle) * (r + 3);
        int x2 = cx + cos(angle) * (r + 7);
        int y2 = cy + sin(angle) * (r + 7);
        tft.drawLine(x1, y1, x2, y2, SUN_COLOR);
    }
}

// Draw cloud shape
static void drawCloud(TFT_eSPI& tft, int cx, int cy, int w, uint16_t color) {
    int h = w / 2;
    tft.fillCircle(cx - w/4, cy, h/2, color);
    tft.fillCircle(cx + w/6, cy - h/4, h/2 + 2, color);
    tft.fillCircle(cx + w/3, cy, h/2 - 1, color);
    tft.fillRect(cx - w/3, cy, w * 2/3, h/2 + 2, color);
}

// Draw rain drops
static void drawRain(TFT_eSPI& tft, int cx, int cy, int w) {
    for (int i = 0; i < 3; i++) {
        int x = cx - w/4 + i * w/4;
        int y = cy + 2 + (i % 2) * 3;
        tft.drawLine(x, y, x - 2, y + 5, RAIN_COLOR);
    }
}

// Draw moon crescent
static void drawMoon(TFT_eSPI& tft, int cx, int cy, int r, uint16_t bg) {
    tft.fillCircle(cx, cy, r, MOON_COLOR);
    tft.fillCircle(cx + r/2, cy - r/4, r, bg);
}

// Draw snowflake pattern
static void drawSnow(TFT_eSPI& tft, int cx, int cy, int size) {
    for (int i = 0; i < 3; i++) {
        float angle = i * PI / 3.0f;
        int dx = cos(angle) * size;
        int dy = sin(angle) * size;
        tft.drawLine(cx - dx, cy - dy, cx + dx, cy + dy, SNOW_COLOR);
    }
}

// Draw lightning bolt
static void drawBolt(TFT_eSPI& tft, int cx, int cy, int h) {
    tft.drawLine(cx, cy, cx - 3, cy + h/2, BOLT_COLOR);
    tft.drawLine(cx - 3, cy + h/2, cx + 2, cy + h/2 - 2, BOLT_COLOR);
    tft.drawLine(cx + 2, cy + h/2 - 2, cx - 1, cy + h, BOLT_COLOR);
}

void drawWeatherIcon(TFT_eSPI& tft, int x, int y, int size, WeatherIcon icon, uint16_t /* color */) {
    int r = size / 3;
    switch (icon) {
        case ICON_SUNNY:
            drawSun(tft, x, y, r);
            break;
        case ICON_PARTLY_CLOUDY:
            drawSun(tft, x - r/2, y - r/2, r * 2/3);
            drawCloud(tft, x + r/3, y + r/3, size * 2/3, CLOUD_COLOR);
            break;
        case ICON_CLOUDY:
            drawCloud(tft, x, y - 2, size * 2/3, CLOUD_COLOR);
            drawCloud(tft, x + 4, y + 5, size * 2/3, 0x7BCF); // slightly darker cloud
            break;
        case ICON_RAIN:
            drawCloud(tft, x, y - 4, size * 2/3, CLOUD_COLOR);
            drawRain(tft, x, y + r/2, size);
            break;
        case ICON_STORM:
            drawCloud(tft, x, y - 6, size * 2/3, 0x6B4D); // dark gray storm cloud
            drawBolt(tft, x, y + 2, size/2);
            break;
        case ICON_SNOW:
            drawCloud(tft, x, y - 6, size * 2/3, CLOUD_COLOR);
            drawSnow(tft, x - 4, y + r/2 + 2, 3);
            drawSnow(tft, x + 4, y + r/2 + 4, 3);
            break;
        case ICON_FOG:
            for (int i = 0; i < 4; i++) {
                int ly = y - size/3 + i * 5;
                tft.drawLine(x - size/3, ly, x + size/3, ly, CLOUD_COLOR);
            }
            break;
        case ICON_WIND:
            for (int i = 0; i < 3; i++) {
                int ly = y - 4 + i * 6;
                int w = size/2 - i * 3;
                tft.drawLine(x - w, ly, x + w, ly, CLOUD_COLOR);
                tft.drawLine(x + w, ly, x + w - 3, ly - 2, CLOUD_COLOR);
            }
            break;
        case ICON_NIGHT_CLEAR:
            drawMoon(tft, x, y, r, TFT_BLACK);
            break;
        default:
            tft.drawCircle(x, y, r, CLOUD_COLOR);
            tft.drawLine(x - r, y - r, x + r, y + r, CLOUD_COLOR);
            break;
    }
}

void drawSmallIcon(TFT_eSPI& tft, int x, int y, WeatherIcon icon, uint16_t color) {
    drawWeatherIcon(tft, x, y, 16, icon, color);
}
