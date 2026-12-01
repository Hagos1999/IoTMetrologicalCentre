#include "ads1115.h"
#include <Wire.h>
#include <Adafruit_ADS1X15.h>

namespace {
  Adafruit_ADS1115 ads;
  bool g_ok = false;
  uint8_t g_addr = 0x48;
}

namespace Ads1115 {

bool begin(uint8_t i2cAddr) {
  g_addr = i2cAddr;
  g_ok = ads.begin(i2cAddr, &Wire);
  if (g_ok) ads.setGain(GAIN_ONE);   // +/-4.096 V full scale, 0.125 mV/bit
  return g_ok;
}

Ads1115Reading read(uint8_t channel) {
  Ads1115Reading r{false, 0, NAN};
  if (channel > 3) return r;
  if (!g_ok) {                      // retry if the chip was missing at boot
    if (!begin(g_addr)) return r;
  }
  // Confirm the chip is still on the bus before trusting the value.
  Wire.beginTransmission(g_addr);
  if (Wire.endTransmission() != 0) { g_ok = false; return r; }

  r.raw = ads.readADC_SingleEnded(channel);
  r.volts = ads.computeVolts(r.raw);
  r.valid = true;
  return r;
}

}  // namespace Ads1115
