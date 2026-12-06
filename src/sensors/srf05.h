#pragma once
#include <Arduino.h>

// HY-SRF05 ultrasonic distance sensor (portable: ESP8266 / ESP32).
// 2-pin mode: trigPin != echoPin. 1-pin mode (OUT/mode pin tied to GND): pass the same pin twice.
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
