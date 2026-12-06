// Copy this file to include/secrets.h and fill in real values.
// include/secrets.h is git-ignored. NEVER commit real credentials.
#pragma once

#define WIFI_SSID            "your-wifi-ssid"
#define WIFI_PASSWORD        "your-wifi-password"

#define THINGSPEAK_CHANNEL_ID   0UL
#define THINGSPEAK_WRITE_KEY    "XXXXXXXXXXXXXXXX"

#define ALERT_PHONE_NUMBER   "+000000000000"   // primary owner: gets greeting/alerts, can send commands
// Optional extra phones allowed to send SMS commands (international format, +234...):
// #define OWNER_PHONE_2        "+000000000000"
// #define OWNER_PHONE_3        "+000000000000"
