#pragma once
#include <Arduino.h>

// Analog pH board (HW-828 / PH-4502C style) read through ADS1115.
// Two-point linear calibration: Po volts (divider compensated) at two known pH values.
struct PhReading {
  bool  valid;
  float poVolts;   // pH board Po voltage (divider compensated)
  float ph;        // NAN if not calibrated
};

struct PhCalibration {
  bool  calibrated;
  float phA, voltsA;   // reference point A
  float phB, voltsB;   // reference point B
};

namespace PhSensor {
  // adsChannel: ADS1115 input; dividerGain: multiply ADC volts by this to get Po volts.
  void begin(uint8_t adsChannel, float dividerGain, const PhCalibration& cal);
  PhReading read();   // averages 10 ADC samples (~90 ms)
}
