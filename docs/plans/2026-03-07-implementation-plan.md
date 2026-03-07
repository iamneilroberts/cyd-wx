# Weather Display Implementation Plan

**Design doc:** `docs/plans/2026-03-07-weather-display-design.md`
**Default location:** Mobile, AL (30.6954, -88.0399)

## Tasks

### Batch 1: Project Scaffold + Config
1. Initialize git repo
2. Create `platformio.ini` with ESP32-2432S028 board config, TFT_eSPI build flags for CYD, lib_deps
3. Create `src/config.h` -- WiFi creds (placeholder), lat/lon, NWS config, refresh intervals, pin defs
4. Create `src/main.cpp` -- minimal setup/loop that initializes TFT and shows "CYD-WX" splash
5. Verify: compiles with `pio run`

### Batch 2: Data Layer -- NWS Client
6. Create `src/data/nws_client.h/cpp` -- fetch current conditions + forecast from NWS API (points -> gridpoint -> forecast)
7. Create `src/data/alert_manager.h/cpp` -- fetch and track active alerts, severity levels, expiry
8. Stub `src/data/radar_client.h/cpp` -- header + empty impl (radar deferred to batch 4)
9. Create `src/data/storage.h/cpp` -- NVS wrapper for persisting settings (units, brightness, alert toggles)
10. Verify: compiles, structs/interfaces correct

### Batch 3: UI Layer -- Views
11. Create `src/ui/palette.h` -- day/night color constants
12. Create `src/ui/icons.h/cpp` -- weather condition icons drawn with TFT primitives
13. Create `src/ui/view_current.h/cpp` -- current conditions renderer
14. Create `src/ui/view_forecast.h/cpp` -- forecast split-screen renderer
15. Create `src/ui/view_alerts.h/cpp` -- alert list renderer
16. Create `src/ui/view_settings.h/cpp` -- settings screen renderer
17. Verify: compiles

### Batch 4: Radar + Main Loop
18. Implement `src/data/radar_client.h/cpp` -- RainViewer API tile fetch
19. Create `src/ui/view_radar.h/cpp` -- PNGdec line-by-line decode + render
20. Wire up `main.cpp` -- view loop, auto-cycle (10s), touch handling (left/right zones, tap/long-press), alert injection, refresh timers, night mode toggle
21. Verify: compiles, full integration

### Batch 5: Polish + Verify
22. Alert visual treatment -- flashing border (warning), amber banner (watch), dot (advisory)
23. RAM/flash check -- verify footprint targets
24. End-to-end test on device if possible
