#pragma once
#include <Arduino.h>

class RadarClient {
public:
    bool fetchTile(double lat, double lon);
    const uint8_t* tileData() const { return _buf; }
    size_t tileSize() const { return _len; }
    String timestamp() const { return _timestamp; }

private:
    uint8_t* _buf = nullptr;
    size_t _len = 0;
    String _timestamp;
};
