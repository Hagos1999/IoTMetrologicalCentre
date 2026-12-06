// Phase 7b: + SIM800L SMS commands (D4 RX / D0 TX): ON/OFF/AUTO pump, readings on request.
// SRF05 in 1-pin mode on D8 (failing, revisit).
// Phase 6: relay R1 refills water (ON < 20 %, OFF at 100 %). R2 wired, held OFF.
// RS485 bus (one module): anemometer -> field5 (m/s), wind vane -> field6 (deg)
#include <Arduino.h>
#include "secrets.h"
#include "net/wifi_conn.h"
#include "net/thingspeak.h"
#include "sensors/dht21.h"
#include "sensors/srf05.h"
#include "sensors/ads1115.h"
#include "sensors/ph_sensor.h"
#include "sensors/anemometer.h"
#include "sensors/wind_vane.h"
#include "actuators/relay.h"
#include "comms/sms_control.h"
#include <Wire.h>
#include <SoftwareSerial.h>

static const uint8_t RELAY_PINS[] = {D3};        // IN1 only (HIGH at boot = OFF); D4 now SIM800L
static const bool    RELAY_ACTIVE_LOW = true;
static const uint8_t RELAY_REFILL = 0;          // R1
static const uint8_t DHT21_PIN = D7;              // GPIO13, see docs/PINMAP.md
static const uint8_t SRF05_PIN = D8;              // GPIO15, 1-pin mode via 1k/2k divider (OUT->GND)
static const uint8_t SIM_RX_PIN = D4;             // GPIO2  <- SIM800L TXD (interrupt-capable)
static const uint8_t SIM_TX_PIN = D0;             // GPIO16 -> 10k/20k divider -> SIM800L RXD
static const uint32_t SIM_BAUD = 9600;            // SIM800 auto-bauds on first "AT"
static const uint8_t I2C_SDA_PIN = D2;            // GPIO4
static const uint8_t I2C_SCL_PIN = D1;            // GPIO5
static const uint8_t ADS1115_ADDR = 0x48;         // ADDR -> GND
static const uint8_t RS485_RX_PIN = D5;           // GPIO14 <- module TXD
static const uint8_t RS485_TX_PIN = D6;           // GPIO12 -> module RXD
static const uint8_t PH_ADS_CHANNEL = 0;          // pH Po -> divider -> A0
static const uint32_t RS485_BAUD = 4800;         // anemometer factory default (datasheet)
// Both sensors ship at address 1. The vane has no documented address register, so the
// ANEMOMETER is moved to 2 (reg 0x07D0, FC 06). Vane stays at 1.
static const uint8_t  WIND_ADDR = 2;              // anemometer (after one-time change)
static const uint8_t  VANE_ADDR = 1;              // wind vane, factory default
// ONE-TIME: set to true, connect ONLY the anemometer, upload, read Serial, then set back
// to false and re-upload. Changes the anemometer from address 1 to WIND_ADDR.
static const bool     SET_ANEMOMETER_ADDRESS = false;
static const float   PH_DIVIDER_GAIN = 1.5f;      // 5k top / 10k bottom -> x2/3, undo x1.5
static const unsigned long READ_MS = 5000;
static const unsigned long UPLOAD_MS = 20000;     // ThingSpeak free tier: >= 15 s

// Water level calibration (sensor mounted above water, pointing down).
static const float LEVEL_EMPTY_CM = 100.0f;  // sensor -> bottom (0 %)
static const float LEVEL_FULL_CM  = 20.0f;   // sensor -> surface when full (100 %)

// Refill rule (hysteresis): R1 ON below LOW, OFF at/above HIGH, unchanged in between.
// Fail-safe: R1 OFF if no valid level for LEVEL_STALE_MS (never run a pump blind).
static const float REFILL_ON_BELOW_PCT = 20.0f;
static const float REFILL_OFF_AT_PCT   = 100.0f;
static const unsigned long LEVEL_STALE_MS = 30000;

// pH calibration {calibrated, pHa, Va, pHb, Vb}. Until calibrated, pH is NOT uploaded.
// APPROXIMATE (2026-12-02): baking soda ~pH 8.3 -> 3.84 V, 5% vinegar ~pH 2.5 -> 4.40 V.
// Offset pot zeroed at 2.50 V with BNC shorted. Redo with 6.86 / 4.00 buffers (+/-0.5 pH now).
static const PhCalibration PH_CAL = { true, 8.3f, 3.84f, 2.5f, 4.40f };

SoftwareSerial rs485(RS485_RX_PIN, RS485_TX_PIN);
SoftwareSerial simSerial;

unsigned long lastRead = 0;
unsigned long lastUpload = 0;

Dht21Reading lastDht{false, NAN, NAN};
unsigned long lastDhtAt = 0;
float lastLevelPct = NAN;
float lastPh = NAN;
unsigned long lastPhAt = 0;
unsigned long lastLevelAt = 0;
float lastWind = NAN;
unsigned long lastWindAt = 0;
float lastVaneDeg = NAN;
const char* lastVaneLabel = "?";
// R1 mode: AUTO = level rule; MANUAL = owner's SMS ON/OFF holds until "AUTO".
bool relayManual = false;
unsigned long lastVaneAt = 0;
bool vaneDue = false;
static const unsigned long RS485_GAP_MS = 500;   // pause between anemometer and vane polls

// One-time anemometer re-address (1 -> WIND_ADDR). Halts afterwards.
static void changeAnemometerAddress() {
  Serial.printf("[WIND] ADDRESS CHANGE MODE: only the anemometer must be connected!\n");
  Anemometer::begin(rs485, 1);
  uint8_t r = Anemometer::setAddress(WIND_ADDR);
  Serial.printf("[WIND] write addr %u at 0x07D0 -> %s\n", WIND_ADDR, Anemometer::errorName(r));
  delay(500);
  Anemometer::begin(rs485, WIND_ADDR);
  AnemometerReading w = Anemometer::read();
  if (w.valid)
    Serial.printf("[WIND] verified at addr %u: speed=%.1f m/s. Set SET_ANEMOMETER_ADDRESS=false and re-upload.\n",
                  WIND_ADDR, w.speedMs);
  else
    Serial.printf("[WIND] no answer at addr %u (%s). Power-cycle the sensor and press RST to retry.\n",
                  WIND_ADDR, Anemometer::errorName(w.error));
  while (true) { delay(1000); }   // stop here on purpose
}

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

// ---- SMS commands (Phase 7b) ----
static bool fresh(unsigned long at) { return at != 0 && millis() - at < 60000UL; }

static String fmt(float v, int dec, const char* unit) {
  return isnan(v) ? String("--") : String(v, dec) + unit;
}

static String readingTemp() { return "Temp " + (lastDht.valid && fresh(lastDhtAt) ? fmt(lastDht.temperatureC, 1, "C") : String("--")); }
static String readingHum()  { return "Hum " + (lastDht.valid && fresh(lastDhtAt) ? fmt(lastDht.humidity, 0, "%") : String("--")); }
static String readingLevel(){ return "Level " + (fresh(lastLevelAt) ? fmt(lastLevelPct, 0, "%") : String("-- (sensor fault)")); }
static String readingPh()   { return "pH " + (fresh(lastPhAt) ? fmt(lastPh, 2, "") : String("--")); }
static String readingWind() {
  String s = "Wind " + (fresh(lastWindAt) ? fmt(lastWind, 1, "m/s") : String("--"));
  if (fresh(lastVaneAt)) s += " from " + String(lastVaneLabel) + " (" + String((int)lastVaneDeg) + "deg)";
  return s;
}
static String readingRelay() {
  return String("Pump ") + (Relay::get(RELAY_REFILL) ? "ON" : "OFF") + (relayManual ? " (MANUAL)" : " (AUTO)");
}

static String handleSmsCommand(const String& cmd) {
  if (cmd == "ON" || cmd == "OFF") {
    relayManual = true;
    Relay::set(RELAY_REFILL, cmd == "ON");
    String r = readingRelay() + ". Send AUTO to return to level control.";
    if (cmd == "ON" && !fresh(lastLevelAt)) r += " WARNING: level sensor not reading!";
    return r;
  }
  if (cmd == "AUTO") { relayManual = false; return "Auto mode: pump ON <20%, OFF at 100%. " + readingLevel(); }
  if (cmd == "TEMP") return readingTemp();
  if (cmd == "HUM")  return readingHum();
  if (cmd == "LEVEL") return readingLevel() + ", " + readingRelay();
  if (cmd == "PH")   return readingPh();
  if (cmd == "WIND") return readingWind();
  if (cmd == "ALL" || cmd == "STATUS")
    return readingTemp() + ", " + readingHum() + ", " + readingLevel() + ", " + readingPh() + ", " +
           readingWind() + ", " + readingRelay();
  if (cmd == "HELP")
    return "Commands: ON, OFF, AUTO, ALL, TEMP, HUM, LEVEL, PH, WIND, HELP";
  return "Unknown command '" + cmd.substring(0, 20) + "'. Send HELP.";
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Relay::begin(RELAY_PINS, 1, RELAY_ACTIVE_LOW);   // first: keep relays OFF
  Serial.println();
  Serial.println("[SYS] IoT Meteorological Centre - Phase 7b SIM800L SMS");
  WifiConn::begin(WIFI_SSID, WIFI_PASSWORD);
  Dht21::begin(DHT21_PIN);
  Srf05::begin(SRF05_PIN, SRF05_PIN);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  i2cScan();
  if (!Ads1115::begin(ADS1115_ADDR)) Serial.println("[ADS1115] not found at 0x48");
  else Serial.println("[ADS1115] OK at 0x48");
  PhSensor::begin(PH_ADS_CHANNEL, PH_DIVIDER_GAIN, PH_CAL);
  rs485.begin(RS485_BAUD);
  if (SET_ANEMOMETER_ADDRESS) changeAnemometerAddress();
  Anemometer::begin(rs485, WIND_ADDR);
  WindVane::begin(rs485, VANE_ADDR);
  simSerial.begin(SIM_BAUD, SWSERIAL_8N1, SIM_RX_PIN, SIM_TX_PIN, false, 256);
  SmsControl::begin(simSerial, ALERT_PHONE_NUMBER, handleSmsCommand);
  lastRead = millis();   // first read after 5 s (DHT needs ~2 s to settle)
}

void loop() {
  unsigned long now = millis();
  WifiConn::update();
  SmsControl::update();

  // Refill control on R1 (only in AUTO; MANUAL = owner decided by SMS).
  if (relayManual) {
    // hold owner's choice
  } else if (!isnan(lastLevelPct) && now - lastLevelAt < LEVEL_STALE_MS) {
    if (lastLevelPct < REFILL_ON_BELOW_PCT) Relay::set(RELAY_REFILL, true);
    else if (lastLevelPct >= REFILL_OFF_AT_PCT) Relay::set(RELAY_REFILL, false);
  } else if (Relay::get(RELAY_REFILL)) {
    Serial.println("[RELAY] level stale -> R1 OFF (fail-safe)");
    Relay::set(RELAY_REFILL, false);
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
      Serial.printf("[SRF05] dist=%.1fcm level=%.1f%% R1=%s\n", s.distanceCm, lastLevelPct,
                    Relay::get(RELAY_REFILL) ? "ON" : "OFF");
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

    AnemometerReading w = Anemometer::read();
    if (w.valid) {
      lastWind = w.speedMs;
      lastWindAt = now;
      Serial.printf("[WIND] speed=%.1f m/s (raw=%u)\n", w.speedMs, w.raw);
    } else if (w.error) {
      Serial.printf("[WIND] read FAILED: %s\n", Anemometer::errorName(w.error));
    } else {
      Serial.printf("[WIND] out of range raw=%u - not uploaded\n", w.raw);
    }
    vaneDue = true;   // vane is read RS485_GAP_MS later (bus needs a quiet gap)
  }

  if (vaneDue && millis() - lastRead >= RS485_GAP_MS) {
    vaneDue = false;
    WindVaneReading v = WindVane::read();
    if (v.valid) {
      lastVaneDeg = v.degrees;
      lastVaneLabel = v.label;
      lastVaneAt = now;
      Serial.printf("[VANE] dir=%u deg (%s, sector %u)\n", v.degrees, v.label, v.sector);
    } else if (v.error) {
      Serial.printf("[VANE] read FAILED: %s\n", Anemometer::errorName(v.error));
    } else {
      Serial.println("[VANE] out of range - not uploaded");
    }
  }

  if (now - lastUpload >= UPLOAD_MS) {
    lastUpload = now;
    // Only upload readings taken within the last upload window; stale -> NAN (omitted).
    bool dhtFresh = lastDht.valid && now - lastDhtAt < UPLOAD_MS;
    bool lvlFresh = !isnan(lastLevelPct) && now - lastLevelAt < UPLOAD_MS;
    bool phFresh = !isnan(lastPh) && now - lastPhAt < UPLOAD_MS;
    bool windFresh = !isnan(lastWind) && now - lastWindAt < UPLOAD_MS;
    bool vaneFresh = !isnan(lastVaneDeg) && now - lastVaneAt < UPLOAD_MS;
    ThingSpeak::upload(dhtFresh ? lastDht.temperatureC : NAN,
                       dhtFresh ? lastDht.humidity : NAN,
                       lvlFresh ? lastLevelPct : NAN,
                       phFresh ? lastPh : NAN,
                       windFresh ? lastWind : NAN,
                       vaneFresh ? lastVaneDeg : NAN,
                       (float)(Relay::get(0) ? 1 : 0));   // F7 relay bitmask
  }
}
