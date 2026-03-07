#include "view_radar.h"
#include <PNGdec.h>

static TFT_eSPI* _radarTft = nullptr;
static int _offsetX = 0;
static int _offsetY = 0;

// PNGdec line callback: render each decoded line directly to TFT
static int pngDrawCallback(PNGDRAW* pDraw) {
    uint16_t lineBuffer[320];
    int y = pDraw->y + _offsetY;
    if (y < 0 || y >= 240) return 1;

    // Convert RGBA pixels to RGB565
    int width = min(pDraw->iWidth, 320);
    uint8_t* src = pDraw->pPixels;
    bool hasAlpha = (pDraw->iPixelType == PNG_PIXEL_TRUECOLOR_ALPHA);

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

        // Skip transparent pixels (keep black background)
        if (a < 32) {
            lineBuffer[dx] = TFT_BLACK;
        } else {
            lineBuffer[dx] = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
        }
    }

    // Only draw the visible portion
    int startX = max(0, _offsetX);
    int endX = min(320, _offsetX + width);
    if (endX > startX) {
        _radarTft->pushImage(startX, y, endX - startX, 1, lineBuffer + startX);
    }
    return 1;
}

void drawRadarView(TFT_eSPI& tft, const RadarClient& radar, const Palette& pal) {
    tft.fillScreen(pal.bg);

    if (radar.tileData() == nullptr || radar.tileSize() == 0) {
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(pal.textDim, pal.bg);
        tft.drawString("Waiting for radar...", 160, 120, 2);
        return;
    }

    // Center 256x256 tile on 320x240 display
    _offsetX = (320 - 256) / 2;  // 32
    _offsetY = (240 - 256) / 2;  // -8
    _radarTft = &tft;

    PNG png;
    int rc = png.openRAM((uint8_t*)radar.tileData(), radar.tileSize(), pngDrawCallback);
    if (rc == PNG_SUCCESS) {
        png.decode(NULL, 0);
        png.close();
    } else {
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(pal.alertWarning, pal.bg);
        tft.drawString("Radar decode error", 160, 120, 2);
        return;
    }

    // Home location crosshair (center of display)
    int cx = 160, cy = 120;
    tft.drawLine(cx - 6, cy, cx - 2, cy, pal.text);
    tft.drawLine(cx + 2, cy, cx + 6, cy, pal.text);
    tft.drawLine(cx, cy - 6, cx, cy - 2, pal.text);
    tft.drawLine(cx, cy + 2, cx, cy + 6, pal.text);

    // Timestamp overlay
    tft.setTextDatum(BR_DATUM);
    tft.setTextColor(pal.text, pal.bg);
    tft.drawString(radar.timestamp(), 316, 236, 1);
}
