#pragma once
#include <Preferences.h>

struct Settings {
    bool useCelsius = false;
    uint8_t windUnits = 0;    // 0=mph, 1=km/h, 2=knots
    bool showWarnings = true;
    bool showWatches = true;
    bool showAdvisories = true;
    uint8_t brightness = 255;
    bool nightMode = false;
};

class Storage {
public:
    void begin();
    void load(Settings& s);
    void save(const Settings& s);

private:
    Preferences _prefs;
};
