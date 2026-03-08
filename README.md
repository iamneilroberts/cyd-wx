# CYD-WX

Weather display for the ESP32-2432S028 "Cheap Yellow Display" (CYD).

Shows NWS weather data and RainViewer radar on a 320x240 ILI9341 TFT with touch navigation.

## Hardware

- **Board**: ESP32-2432S028 (ESP32-WROOM-32, no PSRAM)
- **Display**: 2.8" ILI9341 320x240 TFT (HSPI)
- **Touch**: XPT2046 resistive touch (VSPI, separate SPI bus)
- **Location**: Configured for Mobile, AL

## Views

1. **Current Conditions** — Temperature (with trend arrow), feels-like, humidity (color-coded), wind, weather icon
2. **Forecast** — Multi-period NWS forecast with temperature and conditions
3. **Radar** — RainViewer radar overlay on CartoDB dark map background, zoomable (z=6 regional / z=7 local)
4. **Alerts** — NWS weather alerts with severity indicators (watch banner, warning border flash)
5. **Settings** — Night mode, brightness, temperature units

## Touch Controls

| Action | Behavior |
|--------|----------|
| Tap right | Next view (or zoom in on radar) |
| Tap left | Previous view (or zoom out on radar) |
| Long press left | Toggle night mode |
| Long press right | Enter/exit settings |

Views auto-cycle when idle; touch pauses auto-cycle temporarily.

## Data Sources

- **NWS API** (api.weather.gov) — Current conditions, forecast, alerts
- **RainViewer API** (rainviewer.com) — Radar imagery (green/yellow/red intensity scale)
- **CartoDB** (basemaps.cartocdn.com) — Static map tile backgrounds

## Building

Requires [PlatformIO](https://platformio.org/).

```bash
# Copy and edit config with your WiFi credentials and location
cp src/config.h.example src/config.h
vim src/config.h

# Generate static map tiles (requires Python 3 + Pillow + requests)
python3 tools/generate_static_map.py

# Build and upload
pio run -t upload

# Serial monitor
pio device monitor -b 115200
```

## Project Structure

```
src/
  main.cpp              — Setup, loop, touch handling, view management
  config.h              — WiFi credentials, location, refresh intervals
  data/
    nws_client.cpp/h    — NWS API client (gridpoint, current, forecast)
    alert_manager.cpp/h — NWS alerts with severity classification
    radar_client.cpp/h  — RainViewer radar tile fetcher
    http_util.cpp/h     — Shared WiFiClientSecure singleton
    storage.cpp/h       — Settings persistence (Preferences)
  ui/
    view_current.cpp/h  — Current conditions view
    view_forecast.cpp/h — Forecast view
    view_radar.cpp/h    — Radar view with map background + PNG overlay
    view_alerts.cpp/h   — Alerts view
    view_settings.cpp/h — Settings view
    icons.cpp/h         — Weather condition icons (natural colors)
    palette.h           — Day/night color palettes
    static_map_data.h   — Auto-generated PROGMEM map tiles (256KB)
tools/
  generate_static_map.py — Downloads CartoDB tiles, converts to RGB565 PROGMEM
```

## Memory Budget

- **Flash**: ~1.5 MB (including 256KB map tiles in PROGMEM)
- **RAM**: ~97KB used / 328KB available
- Single shared WiFiClientSecure saves ~40KB per TLS connection

## License

MIT
