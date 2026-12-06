# ThingSpeak

- Channel ID: `THINGSPEAK_CHANNEL_ID` in include/secrets.h = 3605293
- Write API key: `THINGSPEAK_WRITE_KEY` in include/secrets.h
- Free tier: 8 fields/channel, **minimum 15 s between updates** (we upload every **20 s**)

| Field | Quantity | Unit | Phase | Status |
|---|---|---|---|---|
| 1 | Temperature | °C | 1 | **Live** |
| 2 | Relative humidity | % | 1 | **Live** |
| 3 | Water level | % full | 2 | **Live** |
| 4 | pH | pH | 3 | **Live — APPROXIMATE/unreliable** (probe drifts; redo calib with buffers) |
| 5 | Wind speed | m/s | 4 | **Live** (0.1 m/s resolution) |
| 6 | Wind direction | degrees | 5 | **Live** (8 sectors, 45° steps; 0 = N) |
| 7 | Relay states (bitmask) | bit0 = R1 refill, bit1 = R2 (0–3) | 6 | **Live** |
| 8 | System status / error counters | — | 8 | Optional |

## Channel setup (New Channel form — screenshot: docs/images/thingspeak_new_channel.png)
Name: `IoT Meteorological Centre`. Enable ALL 8 fields now (unused ones stay empty; avoids re-editing later):
1 Temperature (C) · 2 Humidity (%) · 3 Ultrasonic level (TBD) · 4 pH · 5 Wind speed (m/s) ·
6 Wind direction (deg) · 7 Relay states · 8 System status. Tick "Show Status" (text status for errors).
After saving: copy Channel ID + Write API Key (API Keys tab) into include/secrets.h. Never commit the key.

> Phase 8 (2026-12-06): all uploaded values are moving averages (T/H 6, level 5, pH 10, wind 6, direction 6 vector-averaged) over 5 s reads. Upload every 5 min via WiFi, or GPRS fallback.
