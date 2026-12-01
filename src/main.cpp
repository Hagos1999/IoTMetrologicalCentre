// Phase 3: DHT21 (F1,F2) + SRF05 level % (F3) + pH via ADS1115 (F4) -> Serial + ThingSpeak
#include <Arduino.h>
#include "secrets.h"
#include "net/wifi_conn.h"
#include "net/thingspeak.h"
#include "sensors/dht21.h"
#include "sensors/srf05.h"
#include "sensors/ads1115.h"
#include "sensors/ph_sensor.h"
#include <Wire.h>

static const uint8_t LED_PIN = LED_BUILTIN;      // GPIO2 / D4, active LOW
static const uint8_t DHT21_PIN = D7;              // GPIO13, see docs/PINMAP.md
static const uint8_t SRF05_TRIG_PIN = D0;         // GPIO16 (D3 blocked boot, see ISSUES.md)
static const uint8_t SRF05_ECHO_PIN = D8;         // GPIO15, via 1k/2k divider
static const uint8_t I2C_SDA_PIN = D2;            // GPIO4
static const uint8_t I2C_SCL_PIN = D1;            // GPIO5
static const uint8_t ADS1115_ADDR = 0x48;         // ADDR -> GND
static const uint8_t PH_ADS_CHANNEL = 0;          // pH Po -> divider -> A0
static const float   PH_DIVIDER_GAIN = 1.5f;      // 5k top / 10k bottom -> x2/3, undo x1.5
static const unsigned long BLINK_FAST_MS = 150;   // fast blink = no WiFi
static const unsigned long BLINK_SLOW_MS = 1000;  // slow blink = WiFi OK
static const unsigned long READ_MS = 5000;
static const unsigned long UPLOAD_MS = 20000;     // ThingSpeak free tier: >= 15 s

// Water level calibration (sensor mounted above water, pointing down).
static const float LEVEL_EMPTY_CM = 100.0f;  // sensor -> bottom (0 %)
static const float LEVEL_FULL_CM  = 20.0f;   // sensor -> surface when full (100 %)

// pH calibration: fill in Po volts measured in pH 7 and pH 4 buffers, then set calibrated=true.
// Until calibrated, pH is shown as voltage only and NOT uploaded.
static const PhCalibration PH_CAL = { false, NAN, NAN };

unsigned long lastBlink = 0;
unsigned long lastRead = 0;
unsigned long lastUpload = 0;
bool ledOn = false;

Dht21Reading lastDht{false, NAN, NAN};
unsigned long lastDhtAt = 0;
float lastLevelPct = NAN;
float lastPh = NAN;
unsigned long lastPhAt = 0;
unsigned long lastLevelAt = 0;

static float distanceToLevelPct(float cm) {
  float pct = (LEVEL_EMPTY_CM - cm) / (LEVEL_EMPTY_CM - LEVEL_FULL_CM) * 100.0f;
  return constrain(pct, 0.0f, 100.0f);
}

static void i2cScan() {
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] device at 0x%02X\n", a);
      found++;
    }
  }
  if (found == 0) Serial.println("[I2C] no devices found (check SDA/SCL/power)");
}

void setup() {
  Serial.begin(115200);
  delay(100);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  Serial.println();
  Serial.println("[SYS] IoT Meteorological Centre - Phase 3 pH");
  WifiConn::begin(WIFI_SSID, WIFI_PASSWORD);
  Dht21::begin(DHT21_PIN);
  Srf05::begin(SRF05_TRIG_PIN, SRF05_ECHO_PIN);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  i2cScan();
  if (!Ads1115::begin(ADS1115_ADDR)) Serial.println("[ADS1115] not found at 0x48");
  else Serial.println("[ADS1115] OK at 0x48");
  PhSensor::begin(PH_ADS_CHANNEL, PH_DIVIDER_GAIN, PH_CAL);
  lastRead = millis();   // first read after 5 s (DHT needs ~2 s to settle)
}

void loop() {
  unsigned long now = millis();
  WifiConn::update();

  unsigned long blinkMs = WifiConn::connected() ? BLINK_SLOW_MS : BLINK_FAST_MS;
  if (now - lastBlink >= blinkMs) {
    lastBlink = now;
    ledOn = !ledOn;
    digitalWrite(LED_PIN, ledOn ? LOW : HIGH);
  }

  if (now - lastRead >= READ_MS) {
    lastRead = now;

    Dht21Reading d = Dht21::read();
    if (d.valid) {
      Serial.printf("[DHT21] T=%.1fC H=%.1f%%\n", d.temperatureC, d.humidity);
      lastDht = d;
      lastDhtAt = now;
    } else {
      Serial.println("[DHT21] read FAILED (check wiring / 10k pull-up)");
    }

    // Use fresh DHT temperature for speed-of-sound compensation if available.
    Srf05Reading s = Srf05::read(d.valid ? d.temperatureC : NAN);
    if (s.valid) {
      lastLevelPct = distanceToLevelPct(s.distanceCm);
      lastLevelAt = now;
      Serial.printf("[SRF05] dist=%.1fcm level=%.1f%%\n", s.distanceCm, lastLevelPct);
    } else {
      Serial.println("[SRF05] read FAILED (no echo / out of range 2-450 cm)");
    }

    PhReading p = PhSensor::read();
    if (!p.valid) {
      Serial.println("[PH] read FAILED (ADS1115 missing or Po out of 0-5 V)");
    } else if (isnan(p.ph)) {
      Serial.printf("[PH] Po=%.3fV (UNCALIBRATED - not uploaded)\n", p.poVolts);
    } else {
      lastPh = p.ph;
      lastPhAt = now;
      Serial.printf("[PH] Po=%.3fV pH=%.2f\n", p.poVolts, p.ph);
    }
  }

  if (now - lastUpload >= UPLOAD_MS) {
    lastUpload = now;
    // Only upload readings taken within the last upload window; stale -> NAN (omitted).
    bool dhtFresh = lastDht.valid && now - lastDhtAt < UPLOAD_MS;
    bool lvlFresh = !isnan(lastLevelPct) && now - lastLevelAt < UPLOAD_MS;
    bool phFresh = !isnan(lastPh) && now - lastPhAt < UPLOAD_MS;
    ThingSpeak::upload(dhtFresh ? lastDht.temperatureC : NAN,
                       dhtFresh ? lastDht.humidity : NAN,
                       lvlFresh ? lastLevelPct : NAN,
                       phFresh ? lastPh : NAN);
  }
}
