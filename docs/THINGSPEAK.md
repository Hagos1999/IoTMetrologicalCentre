# ThingSpeak

- Channel ID: `THINGSPEAK_CHANNEL_ID` in include/secrets.h = 3605293
- Write API key: `THINGSPEAK_WRITE_KEY` in include/secrets.h
- Free tier: 8 fields/channel, **minimum 15 s between updates** (we upload every **20 s**)

| Field | Quantity | Unit | Phase | Status |
|---|---|---|---|---|
| 1 | Temperature | °C | 1 | **Live** |
| 2 | Relative humidity | % | 1 | **Live** |
| 3 | Water level | % full | 2 | **Live** |
| 4 | pH | pH | 3 | Planned |
| 5 | Wind speed | m/s | 4 | Planned |
| 6 | Wind direction | degrees | 5 | Planned |
| 7 | Relay states (bitmask) | — | 6 | Optional |
| 8 | System status / error counters | — | 8 | Optional |

## Channel setup (New Channel form — screenshot: docs/images/thingspeak_new_channel.png)
Name: `IoT Meteorological Centre`. Enable ALL 8 fields now (unused ones stay empty; avoids re-editing later):
1 Temperature (C) · 2 Humidity (%) · 3 Ultrasonic level (TBD) · 4 pH · 5 Wind speed (m/s) ·
6 Wind direction (deg) · 7 Relay states · 8 System status. Tick "Show Status" (text status for errors).
After saving: copy Channel ID + Write API Key (API Keys tab) into include/secrets.h. Never commit the key.
