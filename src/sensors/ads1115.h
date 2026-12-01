#pragma once
#include <Arduino.h>

// ADS1115 16-bit ADC over I2C (portable: ESP8266 / ESP32).
struct Ads1115Reading {
  bool  valid;
  int16_t raw;
  float volts;
};

namespace Ads1115 {
  // Wire must already be started. Returns false if the chip doesn't answer.
  bool begin(uint8_t i2cAddr);
  // Single-ended read of channel 0-3, gain +/-4.096 V (inputs must stay <= VDD).
  Ads1115Reading read(uint8_t channel);
}
