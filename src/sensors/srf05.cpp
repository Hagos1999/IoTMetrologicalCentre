#include "srf05.h"

namespace {
  uint8_t g_trig = 255, g_echo = 255;
  const unsigned long ECHO_TIMEOUT_US = 30000;  // ~5 m round trip
  const float MIN_CM = 2.0f, MAX_CM = 450.0f;

  // Returns echo pulse width in us, or 0 on timeout.
  unsigned long ping() {
    digitalWrite(g_trig, LOW);
    delayMicroseconds(4);
    digitalWrite(g_trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(g_trig, LOW);
    if (g_trig == g_echo) pinMode(g_echo, INPUT);   // 1-pin mode: same wire returns the echo
    unsigned long us = pulseIn(g_echo, HIGH, ECHO_TIMEOUT_US);
    if (g_trig == g_echo) { pinMode(g_trig, OUTPUT); digitalWrite(g_trig, LOW); }
    return us;
  }
}

namespace Srf05 {

void begin(uint8_t trigPin, uint8_t echoPin) {
  g_trig = trigPin;
  g_echo = echoPin;
  digitalWrite(g_trig, LOW);
  pinMode(g_trig, OUTPUT);
  if (g_echo != g_trig) pinMode(g_echo, INPUT);
}

Srf05Reading read(float airTempC) {
  Srf05Reading r{false, NAN};
  if (g_trig == 255) return r;

  float t = isnan(airTempC) ? 20.0f : airTempC;
  float cmPerUs = (331.3f + 0.606f * t) / 10000.0f;   // speed of sound, cm/us

  float d[3];
  int n = 0;
  for (int i = 0; i < 3; i++) {
    unsigned long us = ping();
    if (us > 0) {
      float cm = us * cmPerUs / 2.0f;
      if (cm >= MIN_CM && cm <= MAX_CM) d[n++] = cm;
    }
    delay(30);   // let echoes die out between pings
  }
  if (n == 0) return r;

  // Median (or mean of 2, or the single value).
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++)
      if (d[j] < d[i]) { float tmp = d[i]; d[i] = d[j]; d[j] = tmp; }
  r.distanceCm = (n == 3) ? d[1] : (n == 2 ? (d[0] + d[1]) / 2.0f : d[0]);
  r.valid = true;
  return r;
}

}  // namespace Srf05
