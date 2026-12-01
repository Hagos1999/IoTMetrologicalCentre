#include "wifi_conn.h"
#include <ESP8266WiFi.h>

namespace {
  const char* g_ssid = nullptr;
  const char* g_pass = nullptr;
  const unsigned long RETRY_MS  = 15000;   // restart attempt if not connected after this
  const unsigned long STATUS_MS = 1000;    // "connecting..." print rate
  unsigned long lastAttempt = 0;
  unsigned long lastStatus  = 0;
  bool wasConnected = false;

  void startAttempt() {
    Serial.printf("[WIFI] Connecting to \"%s\"...\n", g_ssid);
    WiFi.disconnect();
    WiFi.begin(g_ssid, g_pass);
    lastAttempt = millis();
  }
}

namespace WifiConn {
  void begin(const char* ssid, const char* password) {
    g_ssid = ssid;
    g_pass = password;
    WiFi.persistent(false);       // don't wear flash writing credentials every boot
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    startAttempt();
  }

  void update() {
    unsigned long now = millis();
    bool isUp = (WiFi.status() == WL_CONNECTED);

    if (isUp && !wasConnected) {
      Serial.printf("[WIFI] Connected in %lu ms. IP=%s  RSSI=%d dBm  GW=%s\n",
                    now - lastAttempt, WiFi.localIP().toString().c_str(),
                    WiFi.RSSI(), WiFi.gatewayIP().toString().c_str());
    } else if (!isUp && wasConnected) {
      Serial.println("[WIFI] Connection lost");
      lastAttempt = now;
    }
    wasConnected = isUp;
    if (isUp) return;

    if (now - lastStatus >= STATUS_MS) {
      lastStatus = now;
      Serial.printf("[WIFI] ...waiting (status=%d)\n", WiFi.status());
    }
    if (now - lastAttempt >= RETRY_MS) {
      Serial.println("[WIFI] Timeout, retrying");
      startAttempt();
    }
  }

  bool connected() { return WiFi.status() == WL_CONNECTED; }
}
