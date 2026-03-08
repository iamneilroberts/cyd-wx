#include "view_radar.h"
#include "static_map_data.h"
#include <PNGdec.h>
#include <esp_task_wdt.h>

static TFT_eSPI* _radarTft = nullptr;
static int _offsetX = 0;
static int _offsetY = 0;
static const uint16_t* _currentMap = nullptr;

// Byte-swap native RGB565 to match PROGMEM convention (setSwapBytes(false))
static inline uint16_t rgb565swap(uint8_t r, uint8_t g, uint8_t b) {
    uint16_t val = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    return (val >> 8) | (val << 8);
}

static int pngDrawCallback(PNGDRAW* pDraw) {
    yield();
    int y = pDraw->y + _offsetY;
    if (y < 0 || y >= 240) return 1;

    uint16_t lineBuffer[320];
    int width = min(pDraw->iWidth, 320);
    uint8_t* src = pDraw->pPixels;
    bool hasAlpha = (pDraw->iPixelType == PNG_PIXEL_TRUECOLOR_ALPHA);

    int startX = max(0, _offsetX);
    int endX = min(320, _offsetX + width);

    // Pre-fill from static map (already byte-swapped)
    for (int dx = startX; dx < endX; dx++) {
        int mapCol = dx - _offsetX;
        if (_currentMap && pDraw->y >= 0 && pDraw->y < STATIC_MAP_H && mapCol >= 0 && mapCol < STATIC_MAP_W) {
            lineBuffer[dx] = _currentMap[pDraw->y * STATIC_MAP_W + mapCol];
        } else {
            lineBuffer[dx] = 0;
        }
    }

    // Overlay radar pixels — remap to green/yellow/red intensity scale
    for (int x = 0; x < width; x++) {
        int dx = x + _offsetX;
        if (dx < 0 || dx >= 320) continue;

        uint8_t r, g, b, a;
        if (hasAlpha) {
            r = src[x * 4];
            g = src[x * 4 + 1];
            b = src[x * 4 + 2];
            a = src[x * 4 + 3];
        } else {
            r = src[x * 3];
            g = src[x * 3 + 1];
            b = src[x * 3 + 2];
            a = 255;
        }

        if (a >= 32) {
            // Compute intensity from source pixel (whatever scheme RainViewer returns)
            uint8_t intensity = (r > g && r > b) ? r : (g > b ? g : b);
            // Remap: green (light) → yellow (moderate) → red (heavy)
            uint8_t nr, ng, nb;
            if (intensity < 128) {
                // Light: green to yellow
                uint8_t t = intensity * 2;  // 0-254
                nr = t;
                ng = 200;
                nb = 0;
            } else {
                // Heavy: yellow to red
                uint8_t t = (intensity - 128) * 2; // 0-254
                nr = 255;
                ng = 200 - t * 200 / 255;
                nb = 0;
            }
            lineBuffer[dx] = rgb565swap(nr, ng, nb);
        }
    }

    if (endX > startX) {
        _radarTft->pushImage(startX, y, endX - startX, 1, lineBuffer + startX);
    }
    return 1;
}

static void drawMapBackground(TFT_eSPI& tft, const uint16_t* mapData) {
    for (int row = 0; row < STATIC_MAP_H; row++) {
        int y = row + _offsetY;
        if (y < 0 || y >= 240) continue;
        tft.pushImage(_offsetX, y, STATIC_MAP_W, 1,
                      &mapData[row * STATIC_MAP_W]);
        if ((row & 0x0F) == 0) yield();
    }
}

static void drawHomeMarker(TFT_eSPI& tft, int zoom) {
    int hx = (zoom == 6) ? HOME_TILE_X_Z6 : HOME_TILE_X_Z7;
    int hy = (zoom == 6) ? HOME_TILE_Y_Z6 : HOME_TILE_Y_Z7;
    int sx = hx + _offsetX;
    int sy = hy + _offsetY;
    if (sx < 4 || sx > 316 || sy < 4 || sy > 236) return;
    tft.fillCircle(sx, sy, 3, TFT_RED);
    tft.drawCircle(sx, sy, 4, TFT_WHITE);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Mobile", sx + 7, sy, 1);
}

static void drawZoomIndicator(TFT_eSPI& tft, int zoom) {
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    const char* label = (zoom == 6) ? "Regional" : "Local";
    tft.drawString(label, 4, 4, 1);
}

void drawRadarView(TFT_eSPI& tft, const RadarClient& radar, const Palette& pal, int zoom) {
    tft.fillScreen(pal.bg);

    _offsetX = (320 - 256) / 2;
    _offsetY = (240 - 256) / 2;
    _radarTft = &tft;
    _currentMap = (zoom == 6) ? static_map_z6 : static_map_z7;

    bool zoomMismatch = (radar.lastZoom() != zoom);
    if (radar.tileData() == nullptr || radar.tileSize() == 0 || zoomMismatch) {
        drawMapBackground(tft, _currentMap);
        drawHomeMarker(tft, zoom);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(pal.textDim, pal.bg);
        tft.drawString(zoomMismatch ? "Loading radar..." : "Waiting for radar...", 160, 140, 2);
    } else {
        static PNG png;
        int rc = png.openRAM((uint8_t*)radar.tileData(), radar.tileSize(), pngDrawCallback);
        if (rc == PNG_SUCCESS) {
            png.decode(NULL, 0);
            png.close();
        } else {
            drawMapBackground(tft, _currentMap);
            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(pal.alertWarning, pal.bg);
            tft.drawString("Radar decode error", 160, 120, 2);
        }
        drawHomeMarker(tft, zoom);
    }

    drawZoomIndicator(tft, zoom);

    tft.setTextDatum(BR_DATUM);
    tft.setTextColor(pal.text, pal.bg);
    tft.drawString(radar.timestamp(), 316, 236, 2);
}
