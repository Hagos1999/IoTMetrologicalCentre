#pragma once
#include <Arduino.h>

// HY-SRF05 ultrasonic distance sensor, TRIG/ECHO mode (portable: ESP8266 / ESP32).
struct Srf05Reading {
  bool  valid;
  float distanceCm;
};

namespace Srf05 {
  void begin(uint8_t trigPin, uint8_t echoPin);
  // Median of 3 pings (~100 ms worst case). Pass air temperature for
  // speed-of-sound compensation, or NAN to assume 20 C.
  Srf05Reading read(float airTempC = NAN);
}
