#pragma once
#include <Arduino.h>

// Non-blocking WiFi station connection with auto-retry.
namespace WifiConn {
  void begin(const char* ssid, const char* password);
  void update();          // call every loop()
  bool connected();
}
