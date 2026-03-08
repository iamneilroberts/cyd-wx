#pragma once
#include <WiFiClientSecure.h>

// Single shared TLS client to avoid multiple ~40KB TLS buffer allocations
WiFiClientSecure& getSecureClient();
