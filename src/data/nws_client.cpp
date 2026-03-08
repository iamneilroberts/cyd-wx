#include "nws_client.h"
#include "http_util.h"
#include "../config.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Read response body with size limit to prevent OOM
static String httpGet(const String& url, int maxLen = 32768) {
    HTTPClient http;
    http.begin(getSecureClient(), url);
    http.addHeader("User-Agent", NWS_USER_AGENT);
    http.addHeader("Accept", "application/geo+json");
    http.setTimeout(15000);

    int code = http.GET();
    String body;
    if (code == 200) {
        int len = http.getSize();
        if (len > maxLen) {
            Serial.printf("NWS response too large: %d > %d\n", len, maxLen);
        } else if (len == -1) {
            // Chunked transfer: read with limit
            WiFiClient* stream = http.getStreamPtr();
            body.reserve(4096);
            uint8_t chunk[512];
            unsigned long start = millis();
            while (stream->connected() && body.length() < (unsigned)maxLen && millis() - start < 15000) {
                int avail = stream->available();
                if (avail > 0) {
                    int toRead = min((int)sizeof(chunk), min(avail, maxLen - (int)body.length()));
                    int n = stream->readBytes(chunk, toRead);
                    body.concat((char*)chunk, n);
                } else {
                    delay(1);
                }
            }
        } else {
            body = http.getString();
        }
    } else {
        Serial.printf("NWS GET %d: %s\n", code, url.c_str());
    }
    http.end();
    return body;
}

bool NWSClient::resolveGridpoint(double lat, double lon) {
    String url = String(NWS_API_BASE) + "/points/" +
                 String(lat, 4) + "," + String(lon, 4);

    String body = httpGet(url, 4096);
    if (body.isEmpty()) return false;

    JsonDocument filter;
    JsonObject fp = filter["properties"].to<JsonObject>();
    fp["gridId"] = true;
    fp["gridX"] = true;
    fp["gridY"] = true;
    fp["observationStations"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) return false;

    JsonObject props = doc["properties"];
    _grid.gridId = props["gridId"].as<String>();
    _grid.gridX = props["gridX"].as<int>();
    _grid.gridY = props["gridY"].as<int>();
    String stationsUrl = props["observationStations"].as<String>();

    Serial.printf("NWS grid: %s %d,%d stations: %s\n",
                  _grid.gridId.c_str(), _grid.gridX, _grid.gridY,
                  stationsUrl.c_str());

    // Get nearest observation station (response can be large, use filter)
    if (stationsUrl.length() > 0) {
        body = httpGet(stationsUrl, 49152);
        if (!body.isEmpty()) {
            JsonDocument stFilter;
            stFilter["features"][0]["properties"]["stationIdentifier"] = true;

            JsonDocument stDoc;
            if (!deserializeJson(stDoc, body, DeserializationOption::Filter(stFilter))) {
                JsonArray features = stDoc["features"];
                if (features.size() > 0) {
                    _grid.stationId = features[0]["properties"]["stationIdentifier"].as<String>();
                }
            }
        }
    }

    _grid.valid = _grid.gridId.length() > 0 && _grid.stationId.length() > 0;
    Serial.printf("NWS station: %s valid: %d\n", _grid.stationId.c_str(), _grid.valid);
    return _grid.valid;
}

bool NWSClient::fetchCurrentConditions() {
    if (!_grid.valid) return false;

    String url = String(NWS_API_BASE) + "/stations/" +
                 _grid.stationId + "/observations/latest";

    String body = httpGet(url, 16384);
    if (body.isEmpty()) return false;

    JsonDocument filter;
    JsonObject fProps = filter["properties"].to<JsonObject>();
    fProps["temperature"]["value"] = true;
    fProps["windChill"]["value"] = true;
    fProps["heatIndex"]["value"] = true;
    fProps["relativeHumidity"]["value"] = true;
    fProps["windSpeed"]["value"] = true;
    fProps["windDirection"]["value"] = true;
    fProps["barometricPressure"]["value"] = true;
    fProps["textDescription"] = true;
    fProps["icon"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) return false;

    JsonObject props = doc["properties"];

    float tempC = props["temperature"]["value"].as<float>();
    if (isnan(tempC)) return false;

    float prevTemp = _current.temperature;
    bool hadPrev = _current.valid;
    _current.temperature = tempC * 9.0f / 5.0f + 32.0f;

    JsonVariant wcVal = props["windChill"]["value"];
    JsonVariant hiVal = props["heatIndex"]["value"];
    if (!wcVal.isNull()) {
        _current.feelsLike = wcVal.as<float>() * 9.0f / 5.0f + 32.0f;
    } else if (!hiVal.isNull()) {
        _current.feelsLike = hiVal.as<float>() * 9.0f / 5.0f + 32.0f;
    } else {
        _current.feelsLike = _current.temperature;
    }

    float humVal = props["relativeHumidity"]["value"].as<float>();
    _current.humidity = isnan(humVal) ? 0 : (int)humVal;

    float windKmh = props["windSpeed"]["value"].as<float>();
    _current.windSpeed = isnan(windKmh) ? 0 : windKmh * 0.621371f;

    JsonVariant windDirVal = props["windDirection"]["value"];
    if (!windDirVal.isNull()) {
        float deg = windDirVal.as<float>();
        const char* dirs[] = {"N","NNE","NE","ENE","E","ESE","SE","SSE",
                              "S","SSW","SW","WSW","W","WNW","NW","NNW"};
        int idx = ((int)(deg / 22.5f + 0.5f)) % 16;
        _current.windDirection = dirs[idx];
    } else {
        _current.windDirection = "--";
    }

    float pressurePa = props["barometricPressure"]["value"].as<float>();
    _current.pressure = isnan(pressurePa) ? 0 : pressurePa / 3386.39f;

    _current.description = props["textDescription"].as<String>();
    _current.icon = props["icon"].as<String>();

    // Temperature trend: compare to previous reading
    if (hadPrev) {
        float delta = _current.temperature - prevTemp;
        if (delta > 0.5f) _current.trend = TREND_RISING;
        else if (delta < -0.5f) _current.trend = TREND_FALLING;
        else _current.trend = TREND_STEADY;
    }
    _current.valid = true;

    Serial.printf("NWS current: %.0fF %s\n", _current.temperature,
                  _current.description.c_str());
    return true;
}

bool NWSClient::fetchForecast() {
    if (!_grid.valid) return false;

    String url = String(NWS_API_BASE) + "/gridpoints/" +
                 _grid.gridId + "/" + String(_grid.gridX) + "," +
                 String(_grid.gridY) + "/forecast";

    String body = httpGet(url, 32768);
    if (body.isEmpty()) return false;

    JsonDocument filter;
    JsonObject fPeriod = filter["properties"]["periods"][0].to<JsonObject>();
    fPeriod["name"] = true;
    fPeriod["temperature"] = true;
    fPeriod["isDaytime"] = true;
    fPeriod["shortForecast"] = true;
    fPeriod["windSpeed"] = true;
    fPeriod["windDirection"] = true;
    fPeriod["icon"] = true;
    fPeriod["probabilityOfPrecipitation"]["value"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) return false;
    body = String(); // free immediately

    JsonArray periods = doc["properties"]["periods"];
    _forecast.count = 0;

    for (JsonObject p : periods) {
        if (_forecast.count >= 14) break;
        ForecastPeriod& fp = _forecast.periods[_forecast.count];
        fp.name = p["name"].as<String>();
        fp.temperature = p["temperature"].as<int>();
        fp.isDaytime = p["isDaytime"].as<bool>();
        fp.shortForecast = p["shortForecast"].as<String>();
        fp.windSpeed = p["windSpeed"].as<String>();
        fp.windDirection = p["windDirection"].as<String>();
        fp.icon = p["icon"].as<String>();

        JsonVariant precip = p["probabilityOfPrecipitation"]["value"];
        fp.precipChance = precip.isNull() ? 0 : precip.as<int>();

        _forecast.count++;
    }

    _forecast.valid = _forecast.count > 0;
    Serial.printf("NWS forecast: %d periods\n", _forecast.count);
    return _forecast.valid;
}
