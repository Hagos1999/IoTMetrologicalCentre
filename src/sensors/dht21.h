#pragma once
#include <Arduino.h>

// DHT21 / AM2301 temperature + humidity sensor (portable: ESP8266 / ESP32).
struct Dht21Reading {
  bool  valid;
  float temperatureC;
  float humidity;     // %RH
};

namespace Dht21 {
  void begin(uint8_t dataPin);
  Dht21Reading read();   // ~5 ms blocking; call no faster than every 2 s
}
