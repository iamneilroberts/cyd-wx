#pragma once
#include <Arduino.h>

enum AlertSeverity {
    ALERT_NONE,
    ALERT_ADVISORY,
    ALERT_WATCH,
    ALERT_WARNING
};

struct WeatherAlert {
    String event;
    String headline;
    AlertSeverity severity;
    String expires;
};

#define MAX_ALERTS 8

class AlertManager {
public:
    bool fetchAlerts(double lat, double lon);
    void purgeExpired();

    int count() const { return _count; }
    bool hasAlerts() const { return _count > 0; }
    AlertSeverity maxSeverity() const;
    const WeatherAlert& getAlert(int i) const { return _alerts[i]; }

private:
    WeatherAlert _alerts[MAX_ALERTS];
    int _count = 0;

    String httpGet(const String& url);
    AlertSeverity parseSeverity(const String& s);
};
