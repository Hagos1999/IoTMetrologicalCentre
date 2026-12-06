#include "ph_sensor.h"
#include "ads1115.h"

namespace {
  uint8_t g_ch = 0;
  float g_gain = 1.0f;
  PhCalibration g_cal{false, NAN, NAN, NAN, NAN};
  const int SAMPLES = 10;
}

namespace PhSensor {

void begin(uint8_t adsChannel, float dividerGain, const PhCalibration& cal) {
  g_ch = adsChannel;
  g_gain = dividerGain;
  g_cal = cal;
}

PhReading read() {
  PhReading r{false, NAN, NAN};
  float sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    Ads1115Reading a = Ads1115::read(g_ch);
    if (!a.valid) return r;           // ADS1115 missing -> invalid
    sum += a.volts;
  }
  r.poVolts = (sum / SAMPLES) * g_gain;

  // Po should be 0-5 V; outside means wiring fault or floating input.
  if (r.poVolts < 0.05f || r.poVolts > 5.2f) return r;
  r.valid = true;

  if (g_cal.calibrated && fabsf(g_cal.voltsB - g_cal.voltsA) > 0.05f) {
    float slope = (g_cal.phB - g_cal.phA) / (g_cal.voltsB - g_cal.voltsA);  // pH per volt
    float ph = g_cal.phA + (r.poVolts - g_cal.voltsA) * slope;
    if (ph >= 0.0f && ph <= 14.0f) r.ph = ph;
  }
  return r;
}

}  // namespace PhSensor
