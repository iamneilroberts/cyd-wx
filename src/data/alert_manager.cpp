#include "alert_manager.h"
#include "../config.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>

String AlertManager::httpGet(const String& url) {
    HTTPClient http;
    http.begin(url);
    http.addHeader("User-Agent", NWS_USER_AGENT);
    http.addHeader("Accept", "application/geo+json");

    int code = http.GET();
    String body;
    if (code == 200) {
        body = http.getString();
    }
    http.end();
    return body;
}

AlertSeverity AlertManager::parseSeverity(const String& s) {
    if (s == "Extreme" || s == "Severe") return ALERT_WARNING;
    if (s == "Moderate") return ALERT_WATCH;
    if (s == "Minor") return ALERT_ADVISORY;
    return ALERT_ADVISORY;
}

bool AlertManager::fetchAlerts(double lat, double lon) {
    String url = String(NWS_API_BASE) + "/alerts/active?point=" +
                 String(lat, 4) + "," + String(lon, 4);

    String body = httpGet(url);
    if (body.isEmpty()) return false;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body);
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
    // Simple approach: rely on re-fetch to clear expired alerts
    // NWS only returns active alerts, so next fetch replaces the list
}
