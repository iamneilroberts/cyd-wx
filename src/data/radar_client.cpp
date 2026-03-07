#include "radar_client.h"
#include "../config.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <math.h>

// RainViewer tile math: convert lat/lon to tile x/y at zoom level
static void latLonToTile(double lat, double lon, int zoom, int& tileX, int& tileY) {
    int n = 1 << zoom;
    tileX = (int)((lon + 180.0) / 360.0 * n);
    double latRad = lat * PI / 180.0;
    tileY = (int)((1.0 - log(tan(latRad) + 1.0 / cos(latRad)) / PI) / 2.0 * n);
}

bool RadarClient::fetchTile(double lat, double lon) {
    // Step 1: Get latest radar timestamp from RainViewer API
    HTTPClient http;
    http.begin("https://api.rainviewer.com/public/weather-maps.json");
    int code = http.GET();
    if (code != 200) {
        http.end();
        return false;
    }

    String body = http.getString();
    http.end();

    JsonDocument doc;
    if (deserializeJson(doc, body)) return false;

    // Get most recent radar frame
    JsonArray radar = doc["radar"]["past"];
    if (radar.size() == 0) return false;

    long ts = radar[radar.size() - 1]["path"].as<String>().isEmpty()
        ? 0 : radar[radar.size() - 1]["path"].as<String>().substring(1).toInt();
    String path = radar[radar.size() - 1]["path"].as<String>();

    // Save human-readable timestamp
    time_t t = ts;
    struct tm* tm = gmtime(&t);
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "%02d:%02d UTC", tm->tm_hour, tm->tm_min);
    _timestamp = String(tbuf);

    // Step 2: Build tile URL
    // Zoom 6 gives good regional coverage for a 256x256 tile
    int zoom = 6;
    int tileX, tileY;
    latLonToTile(lat, lon, zoom, tileX, tileY);

    // RainViewer tile URL: /v2/radar/{path}/{size}/{z}/{x}/{y}/{color}/{options}.png
    String tileUrl = "https://tilecache.rainviewer.com" + path +
                     "/256/" + String(zoom) + "/" + String(tileX) + "/" +
                     String(tileY) + "/2/1_1.png";

    Serial.printf("Radar tile: %s\n", tileUrl.c_str());

    // Step 3: Fetch PNG tile
    http.begin(tileUrl);
    code = http.GET();
    if (code != 200) {
        Serial.printf("Radar tile fetch failed: %d\n", code);
        http.end();
        return false;
    }

    int len = http.getSize();
    if (len <= 0 || len > 65536) {
        http.end();
        return false;
    }

    // Free old buffer
    if (_buf) {
        free(_buf);
        _buf = nullptr;
        _len = 0;
    }

    _buf = (uint8_t*)malloc(len);
    if (!_buf) {
        http.end();
        return false;
    }

    WiFiClient* stream = http.getStreamPtr();
    size_t read = 0;
    while (read < (size_t)len) {
        size_t avail = stream->available();
        if (avail) {
            size_t chunk = stream->readBytes(_buf + read, min(avail, (size_t)(len - read)));
            read += chunk;
        } else {
            delay(1);
        }
    }
    _len = read;
    http.end();

    Serial.printf("Radar tile: %d bytes\n", _len);
    return _len > 0;
}
