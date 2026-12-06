#pragma once
#include <Arduino.h>

// Multi-channel relay board (portable: ESP8266 / ESP32). Pins are driven to OFF
// before being made outputs, so relays never click at boot.
namespace Relay {
  static const uint8_t MAX_CHANNELS = 4;
  void begin(const uint8_t* pins, uint8_t count, bool activeLow);
  void set(uint8_t channel, bool on);   // channel 0-based
  bool get(uint8_t channel);
}
