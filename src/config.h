#pragma once

// WiFi
#define WIFI_SSID "ATTGpyJKmS"
#define WIFI_PASS "cw7nqpsr?sun"

// Location (Mobile, AL)
#define HOME_LAT 30.6954
#define HOME_LON -88.0399

// NWS API base
#define NWS_API_BASE "https://api.weather.gov"
#define NWS_USER_AGENT "(cyd-wx, github.com/cyd-wx)"

// Refresh intervals (ms)
#define REFRESH_CURRENT   (5UL * 60 * 1000)
#define REFRESH_FORECAST  (30UL * 60 * 1000)
#define REFRESH_RADAR     (5UL * 60 * 1000)
#define REFRESH_ALERTS    (2UL * 60 * 1000)

// Auto-cycle
#define VIEW_CYCLE_MS 10000
#define TOUCH_TIMEOUT_MS 30000

// Long press threshold
#define LONG_PRESS_MS 1000

// Backlight
#define TFT_BL_PIN 21
#define TFT_BL_CHANNEL 0
