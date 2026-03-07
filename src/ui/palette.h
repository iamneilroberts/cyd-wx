#pragma once
#include <TFT_eSPI.h>

struct Palette {
    uint16_t bg;
    uint16_t text;
    uint16_t textDim;
    uint16_t accent;
    uint16_t tempHigh;
    uint16_t tempLow;
    uint16_t precip;
    uint16_t wind;
    uint16_t pressure;
    uint16_t divider;
    uint16_t alertWarning;
    uint16_t alertWatch;
    uint16_t alertAdvisory;
    uint16_t headerBg;
};

const Palette DAY_PALETTE = {
    .bg           = TFT_BLACK,
    .text         = TFT_WHITE,
    .textDim      = 0x8410,    // gray
    .accent       = 0x04FF,    // cyan
    .tempHigh     = 0xFBE0,    // warm orange
    .tempLow      = 0x5D7F,    // cool blue
    .precip       = 0x04FF,    // cyan
    .wind         = 0xBDF7,    // light gray
    .pressure     = 0x8410,    // gray
    .divider      = 0x3186,    // dark gray
    .alertWarning = TFT_RED,
    .alertWatch   = 0xFD20,    // amber
    .alertAdvisory= 0x8410,   // gray
    .headerBg     = 0x1082,    // very dark gray
};

const Palette NIGHT_PALETTE = {
    .bg           = TFT_BLACK,
    .text         = 0xFB00,    // amber
    .textDim      = 0x7980,    // dim red
    .accent       = 0xF800,    // red
    .tempHigh     = 0xFB00,    // amber
    .tempLow      = 0x7980,    // dim red
    .precip       = 0xF800,    // red
    .wind         = 0x7980,    // dim red
    .pressure     = 0x7980,    // dim red
    .divider      = 0x3000,    // very dark red
    .alertWarning = TFT_RED,
    .alertWatch   = 0xFB00,    // amber
    .alertAdvisory= 0x7980,   // dim red
    .headerBg     = 0x1000,    // very dark red
};
