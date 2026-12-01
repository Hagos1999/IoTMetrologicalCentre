#include "dht21.h"
#include <DHT.h>

namespace {
  DHT* dht = nullptr;
}

namespace Dht21 {

void begin(uint8_t dataPin) {
  static DHT sensor(dataPin, DHT21);
  dht = &sensor;
  dht->begin();
}

Dht21Reading read() {
  Dht21Reading r{false, NAN, NAN};
  if (!dht) return r;

  float h = dht->readHumidity();
  float t = dht->readTemperature();   // Celsius

  // Reject NaN (timeout/checksum) and values outside DHT21 spec.
  if (isnan(h) || isnan(t)) return r;
  if (t < -40.0f || t > 80.0f || h < 0.0f || h > 100.0f) return r;

  r.valid = true;
  r.temperatureC = t;
  r.humidity = h;
  return r;
}

}  // namespace Dht21
