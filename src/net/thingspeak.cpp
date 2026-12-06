#include "thingspeak.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include "secrets.h"

namespace ThingSpeak {

String buildPath(const float f[7]) {
  String query;
  for (int i = 0; i < 7; i++) {
    if (!isnan(f[i])) query += "&field" + String(i + 1) + "=" + String(f[i], 2);
  }
  if (query.length() == 0) return "";
  return String("/update?api_key=") + THINGSPEAK_WRITE_KEY + query;
}

bool accepted(int code, const String& body, const char* via, const String& path) {
  long entryId = body.toInt();   // ThingSpeak returns entry id, or "0" on rejection
  int q = path.indexOf("&field");
  const char* fields = q >= 0 ? path.c_str() + q + 1 : "";
  if (code == 200 && entryId > 0) {
    Serial.printf("[TS] OK via %s entry=%ld (%s)\n", via, entryId, fields);
    return true;
  }
  Serial.printf("[TS] FAILED via %s http=%d body=\"%s\" (-1 = no connection; 0 = bad key or <15 s)\n",
                via, code, body.c_str());
  return false;
}

bool uploadWifi(const String& path) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[TS] WiFi upload skipped: WiFi not connected");
    return false;
  }
  WiFiClient client;
  HTTPClient http;
  http.setTimeout(5000);
  if (!http.begin(client, String("http://") + HOST + path)) {
    Serial.println("[TS] http.begin failed");
    return false;
  }
  int code = http.GET();
  String body = (code > 0) ? http.getString() : "";
  http.end();
  return accepted(code, body, "WiFi", path);
}

}  // namespace ThingSpeak
