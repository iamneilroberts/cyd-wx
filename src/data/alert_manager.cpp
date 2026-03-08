#include "alert_manager.h"
#include "http_util.h"
#include "../config.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>

AlertSeverity AlertManager::parseSeverity(const String& s) {
    if (s == "Extreme" || s == "Severe") return ALERT_WARNING;
    if (s == "Moderate") return ALERT_WATCH;
    if (s == "Minor") return ALERT_ADVISORY;
    return ALERT_ADVISORY;
}

bool AlertManager::fetchAlerts(double lat, double lon) {
    String url = String(NWS_API_BASE) + "/alerts/active?point=" +
                 String(lat, 4) + "," + String(lon, 4);

    HTTPClient http;
    http.begin(getSecureClient(), url);
    http.addHeader("User-Agent", NWS_USER_AGENT);
    http.addHeader("Accept", "application/geo+json");
    http.setTimeout(10000);

    int code = http.GET();
    if (code != 200) {
        http.end();
        return false;
    }

    // Filter to only fields we need
    JsonDocument filter;
    JsonObject fa = filter["features"][0]["properties"].to<JsonObject>();
    fa["event"] = true;
    fa["headline"] = true;
    fa["severity"] = true;
    fa["expires"] = true;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, *http.getStreamPtr(),
        DeserializationOption::Filter(filter));
    http.end();

    if (err) return false;

    JsonArray features = doc["features"];
    _count = 0;

    for (JsonObject f : features) {
        if (_count >= MAX_ALERTS) break;
        JsonObject props = f["properties"];

        WeatherAlert& a = _alerts[_count];
        a.event = props["event"].as<String>();
        a.headline = props["headline"].as<String>();
        a.severity = parseSeverity(props["severity"].as<String>());
        a.expires = props["expires"].as<String>();
        _count++;
    }

    Serial.printf("NWS alerts: %d active\n", _count);
    return true;
}

AlertSeverity AlertManager::maxSeverity() const {
    AlertSeverity max = ALERT_NONE;
    for (int i = 0; i < _count; i++) {
        if (_alerts[i].severity > max) max = _alerts[i].severity;
    }
    return max;
}

void AlertManager::purgeExpired() {
}
