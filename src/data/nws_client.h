#pragma once
#include <Arduino.h>

struct NWSGridpoint {
    String gridId;     // e.g. "MOB"
    int gridX;
    int gridY;
    String stationId;  // nearest observation station
    bool valid = false;
};

enum TempTrend { TREND_UNKNOWN, TREND_RISING, TREND_FALLING, TREND_STEADY };

struct CurrentConditions {
    float temperature;     // in configured units
    float feelsLike;
    int humidity;
    float windSpeed;       // mph
    String windDirection;
    float pressure;        // inHg
    String description;
    String icon;           // NWS icon URL (used to derive condition)
    TempTrend trend = TREND_UNKNOWN;
    bool valid = false;
};

struct ForecastPeriod {
    String name;           // "Today", "Tonight", etc.
    int temperature;
    bool isDaytime;
    String shortForecast;
    int precipChance;
    String windSpeed;
    String windDirection;
    String icon;
};

struct Forecast {
    ForecastPeriod periods[14];
    int count = 0;
    bool valid = false;
};

class NWSClient {
public:
    bool resolveGridpoint(double lat, double lon);
    bool fetchCurrentConditions();
    bool fetchForecast();

    const NWSGridpoint& getGridpoint() const { return _grid; }
    const CurrentConditions& getCurrent() const { return _current; }
    const Forecast& getForecast() const { return _forecast; }

private:
    NWSGridpoint _grid;
    CurrentConditions _current;
    Forecast _forecast;
};
