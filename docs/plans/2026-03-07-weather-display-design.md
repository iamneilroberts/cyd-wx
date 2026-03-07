# Weather Display -- CYD Edition

**Date:** 2026-03-07
**Hardware:** ESP32-2432S028 (CYD) -- ESP32-WROOM-32, 2.8" ILI9341 320x240 TFT, XPT2046 touch, no PSRAM

## Data Sources

- **NWS API (weather.gov)** -- current conditions, forecast, severe weather alerts. Free, no API key, US-only.
- **RainViewer API** -- single radar tile for current precipitation. Free, no API key.

## Views

Auto-cycle order: Current -> Forecast -> Radar (+ Alerts when any active). ~10s per screen. Pauses on touch, resumes after inactivity.

### 1. Current Conditions
- Temperature (large), feels-like, humidity, wind speed/direction, pressure, conditions text
- Weather condition icon (sun, cloud, rain, etc. drawn with TFT primitives)
- Alert indicator dot: red (warning), amber (watch), gray (advisory) when any active

### 2. Forecast (single screen, split layout)
- **Left ~160px:** Today detail -- high/low, 3-hour temp blocks, precip %, wind
- **Right ~160px:** 5-day summary -- day name, simple icon, high/low, precip % per row

### 3. Radar
- Single 256x256 RainViewer PNG tile centered on home location
- Decoded with PNGdec library (chunk-by-chunk, no full output buffer needed)
- Home location marker in center
- Timestamp overlay showing radar scan time

### 4. Alerts (conditional -- only in rotation when alerts are active)
- Lists active alerts: severity color, event type, headline
- Scrollable if multiple alerts
- Appears in auto-cycle only when alerts exist

## Alert Visual Treatment

| Severity | On other views | Auto-cycle |
|----------|---------------|------------|
| Warning | Flashing red border | Alert screen auto-injects into rotation |
| Watch | Amber banner across top | Alert screen in rotation |
| Advisory | Small colored dot/icon | Alert screen in rotation, no banner |

## Touch Controls

Two zones (left half / right half) for reliability.

| Zone | Tap | Long press (1s) |
|------|-----|-----------------|
| Left half | Previous view | Night mode toggle |
| Right half | Next view | Enter/exit settings |

## Settings Screen (manual access only, via long press right)

- Units: F/C
- Wind units: mph / km/h / knots
- Alert levels: toggle warning/watch/advisory visibility
- Brightness: adjustable
- All persisted to NVS

## Night Mode

Amber/red palette, toggled via long press left half. Same approach as ADS-B project.

## Refresh Intervals

| Data | Interval |
|------|----------|
| Current conditions | 5 min |
| Forecast | 30 min |
| Radar tile | 5 min |
| Alerts | 2 min |

## Architecture

Follows ADS-B project patterns:

```
src/
  config.h          -- WiFi, home lat/lon, intervals, NWS station
  main.cpp          -- view loop, touch handling, auto-cycle, alert injection
  data/
    nws_client.h/cpp    -- NWS API: current conditions, forecast, alerts
    radar_client.h/cpp  -- RainViewer API: fetch radar tile PNG
    alert_manager.h/cpp -- track active alerts, severity levels, expiry
    storage.h/cpp       -- NVS persistence for settings
  ui/
    view_current.h/cpp  -- current conditions renderer
    view_forecast.h/cpp -- forecast split-screen renderer
    view_radar.h/cpp    -- radar tile renderer (PNGdec decode + blit)
    view_alerts.h/cpp   -- alert list renderer
    view_settings.h/cpp -- settings screen renderer
    icons.h/cpp         -- weather condition icons (TFT primitives)
    palette.h           -- day/night color palettes
```

## Dependencies

```ini
lib_deps =
    bodmer/TFT_eSPI@^2.5.43
    bblanchon/ArduinoJson@^7.0.0
    bitbank2/PNGdec@^1.0.1
```

## RAM/Flash Considerations

- No PSRAM: PNG decode must be chunk-by-chunk (PNGdec supports this)
- Radar tile: decode line-by-line, render directly to TFT, no full framebuffer
- JSON responses from NWS can be large; parse with streaming/filter in ArduinoJson
- Target similar footprint to ADS-B project (~20% RAM, <90% flash)

## Future (not in scope now)
- Buzzer/speaker for audible alert tones
- Radar animation (multiple frames)
- Additional data sources (air quality, UV index)
