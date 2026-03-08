#pragma once
#include <Arduino.h>

class RadarClient {
public:
    bool fetchTile(double lat, double lon, int zoom = 7);
    const uint8_t* tileData() const { return _buf; }
    size_t tileSize() const { return _len; }
    String timestamp() const { return _timestamp; }
    int lastZoom() const { return _lastZoom; }

private:
    uint8_t* _buf = nullptr;
    size_t _len = 0;
    String _timestamp;
    int _lastZoom = 7;
};
