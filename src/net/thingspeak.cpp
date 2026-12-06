#include "thingspeak.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include "secrets.h"

namespace ThingSpeak {

bool upload(float field1, float field2, float field3, float field4, float field5, float field6, float field7) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[TS] skipped: WiFi down");
    return false;
  }

  const float f[7] = {field1, field2, field3, field4, field5, field6, field7};
  String query;
  for (int i = 0; i < 7; i++) {
    if (!isnan(f[i])) query += "&field" + String(i + 1) + "=" + String(f[i], 2);
  }
  if (query.length() == 0) {
    Serial.println("[TS] skipped: no valid fields");
    return false;
  }

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(5000);

  String url = String("http://api.thingspeak.com/update?api_key=") + THINGSPEAK_WRITE_KEY + query;

  if (!http.begin(client, url)) {
    Serial.println("[TS] http.begin failed");
    return false;
  }
  int code = http.GET();
  String body = (code > 0) ? http.getString() : "";
  http.end();

  long entryId = body.toInt();   // ThingSpeak returns entry id, or "0" on rejection
  if (code == 200 && entryId > 0) {
    Serial.printf("[TS] OK entry=%ld (%s)\n", entryId, query.c_str() + 1);
    return true;
  }
  Serial.printf("[TS] FAILED http=%d body=\"%s\" (0 = bad key or <15 s since last)\n",
                code, body.c_str());
  return false;
}

}  // namespace ThingSpeak
