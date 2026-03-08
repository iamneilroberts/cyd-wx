#include "http_util.h"

static WiFiClientSecure _client;

WiFiClientSecure& getSecureClient() {
    _client.setInsecure();
    return _client;
}
