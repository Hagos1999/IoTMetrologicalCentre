#pragma once
#include <Arduino.h>

// Minimal ThingSpeak HTTP uploader. Pass NAN for any field to leave it out.
namespace ThingSpeak {
  static const char* const HOST = "api.thingspeak.com";

  // "/update?api_key=...&field1=..&field2=.." or "" if no valid field.
  // Same path works over WiFi (here) or GPRS (SmsControl::httpGet).
  String buildPath(const float fields[7]);

  // Upload over WiFi. Returns true if ThingSpeak accepted it (entry id > 0).
  bool uploadWifi(const String& path);

  // Shared result check: HTTP 200 and a body with an entry id > 0.
  bool accepted(int httpCode, const String& body, const char* via, const String& path);
}
