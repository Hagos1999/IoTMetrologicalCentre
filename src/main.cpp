// Phase 0, step 2: Blink + Serial hello + WiFi connect test (non-blocking)
#include <Arduino.h>
#include "secrets.h"
#include "net/wifi_conn.h"

static const uint8_t LED_PIN = LED_BUILTIN;   // GPIO2 / D4, active LOW
static const unsigned long BLINK_FAST_MS = 150;  // fast blink = no WiFi
static const unsigned long BLINK_SLOW_MS = 1000; // slow blink = WiFi OK
static const unsigned long HELLO_MS = 10000;

unsigned long lastBlink = 0;
unsigned long lastHello = 0;
bool ledOn = false;

void setup() {
  Serial.begin(115200);
  delay(100);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  Serial.println();
  Serial.println("[SYS] IoT Meteorological Centre - Phase 0 WiFi test");
  WifiConn::begin(WIFI_SSID, WIFI_PASSWORD);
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

  if (now - lastHello >= HELLO_MS) {
    lastHello = now;
    Serial.printf("[SYS] uptime=%lus wifi=%s heap=%u\n", now / 1000,
                  WifiConn::connected() ? "UP" : "DOWN", ESP.getFreeHeap());
  }
}
