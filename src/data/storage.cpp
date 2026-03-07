#include "storage.h"

void Storage::begin() {
    _prefs.begin("cyd-wx", false);
}

void Storage::load(Settings& s) {
    s.useCelsius = _prefs.getBool("celsius", false);
    s.windUnits = _prefs.getUChar("windUnits", 0);
    s.showWarnings = _prefs.getBool("showWarn", true);
    s.showWatches = _prefs.getBool("showWatch", true);
    s.showAdvisories = _prefs.getBool("showAdv", true);
    s.brightness = _prefs.getUChar("bright", 255);
    s.nightMode = _prefs.getBool("night", false);
}

void Storage::save(const Settings& s) {
    _prefs.putBool("celsius", s.useCelsius);
    _prefs.putUChar("windUnits", s.windUnits);
    _prefs.putBool("showWarn", s.showWarnings);
    _prefs.putBool("showWatch", s.showWatches);
    _prefs.putBool("showAdv", s.showAdvisories);
    _prefs.putUChar("bright", s.brightness);
    _prefs.putBool("night", s.nightMode);
}
