#include "nws_client.h"
#include "../config.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>

String NWSClient::httpGet(const String& url) {
    HTTPClient http;
    http.begin(url);
    http.addHeader("User-Agent", NWS_USER_AGENT);
    http.addHeader("Accept", "application/geo+json");

    int code = http.GET();
    String body;
    if (code == 200) {
        body = http.getString();
    } else {
        Serial.printf("NWS GET %s -> %d\n", url.c_str(), code);
    }
    http.end();
    return body;
}

bool NWSClient::resolveGridpoint(double lat, double lon) {
    String url = String(NWS_API_BASE) + "/points/" +
                 String(lat, 4) + "," + String(lon, 4);

    String body = httpGet(url);
    if (body.isEmpty()) return false;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body);
    if (err) {
        Serial.printf("NWS points parse error: %s\n", err.c_str());
        return false;
    }

    JsonObject props = doc["properties"];
    _grid.gridId = props["gridId"].as<String>();
    _grid.gridX = props["gridX"].as<int>();
    _grid.gridY = props["gridY"].as<int>();

    // Get nearest observation station
    String stationsUrl = props["observationStations"].as<String>();
    if (stationsUrl.length() > 0) {
        String stBody = httpGet(stationsUrl);
        if (!stBody.isEmpty()) {
            JsonDocument stDoc;
            if (!deserializeJson(stDoc, stBody)) {
                JsonArray features = stDoc["features"];
                if (features.size() > 0) {
                    String stId = features[0]["properties"]["stationIdentifier"].as<String>();
                    _grid.stationId = stId;
                }
            }
        }
    }

    _grid.valid = _grid.gridId.length() > 0 && _grid.stationId.length() > 0;
    Serial.printf("NWS grid: %s %d,%d station: %s\n",
                  _grid.gridId.c_str(), _grid.gridX, _grid.gridY,
                  _grid.stationId.c_str());
    return _grid.valid;
}

bool NWSClient::fetchCurrentConditions() {
    if (!_grid.valid) return false;

    String url = String(NWS_API_BASE) + "/stations/" +
                 _grid.stationId + "/observations/latest";

    String body = httpGet(url);
    if (body.isEmpty()) return false;

    // Filter to only extract fields we need (saves RAM on large responses)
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
    DeserializationError err = deserializeJson(doc, body,
        DeserializationOption::Filter(filter));
    if (err) return false;

    JsonObject props = doc["properties"];

    // NWS returns values with unitCode; temperature in C
    float tempC = props["temperature"]["value"].as<float>();
    if (isnan(tempC)) return false;

    _current.temperature = tempC * 9.0f / 5.0f + 32.0f; // store as F

    // Feels like: prefer windChill, fall back to heatIndex, then actual temp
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

    // Wind in km/h from NWS, convert to mph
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

    // Pressure in Pa, convert to inHg
    float pressurePa = props["barometricPressure"]["value"].as<float>();
    _current.pressure = isnan(pressurePa) ? 0 : pressurePa / 3386.39f;

    _current.description = props["textDescription"].as<String>();
    _current.icon = props["icon"].as<String>();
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

    String body = httpGet(url);
    if (body.isEmpty()) return false;

    // Filter forecast to only fields we use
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
    DeserializationError err = deserializeJson(doc, body,
        DeserializationOption::Filter(filter));
    if (err) return false;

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

        // Precip chance from probabilityOfPrecipitation
        JsonVariant precip = p["probabilityOfPrecipitation"]["value"];
        fp.precipChance = precip.isNull() ? 0 : precip.as<int>();

        _forecast.count++;
    }

    _forecast.valid = _forecast.count > 0;
    Serial.printf("NWS forecast: %d periods\n", _forecast.count);
    return _forecast.valid;
}
