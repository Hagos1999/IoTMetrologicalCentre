# Progress

**CURRENT PHASE:** Phase 3 — ADS1115 + pH (not started)
**NEXT STEP:** Wait for "Next phase", then ask pH sensor output type (analog vs RS485) and ADS1115 address.
**BOARD:** LoLin NodeMCU v3 now → **ESP32 later** (D-005).

| Phase | Module | Status | Date | Notes |
|---|---|---|---|---|
| 0 | Project setup, memory files, pin budget, blink, WiFi test | **Done** | 2026-12-01 | Blink/hello + WiFi connect tested OK. ThingSpeak channel 3605293 created |
| 1 | DHT21 → Serial → ThingSpeak (F1 temp, F2 humidity) | **Done** | 2026-12-01 | DHT21 on D7, read 5 s, upload 20 s. Tested OK on ThingSpeak |
| 2 | HY-SRF05 → Serial → ThingSpeak (F3) | **Done** | 2026-12-01 | Water level %, TRIG D3, ECHO D8 via 1k/2k. Bench-tested with wall (100/20 cm) |
| 3 | ADS1115 + pH Y2501 → ThingSpeak (F4) | Not started | | Confirm analog vs RS485; 2/3-point calibration |
| 4 | MAX485 + Anemometer (Modbus RTU) → ThingSpeak (F5 m/s) | Not started | | Ask address, baud, registers; test alone |
| 5 | Wind vane on same RS485 bus → ThingSpeak (F6 deg + label) | Not started | | Ensure unique Modbus addresses |
| 6 | 4-channel relay control (opt. F7) | Not started | | Ask loads/rules; active-LOW? no click at boot |
| 7 | SIM800L | Not started | | Ask use cases; 2 A burst supply, common GND |
| 8 | Integration + hardening (opt. F8 status) | Not started | | Scheduler, WiFi reconnect, watchdog, README |

## Session log
- **2026-12-01**
  - Created memory files (CLAUDE.md, docs/*), .gitignore entry for secrets, secrets template.
  - Produced full pin budget: requirement exceeds safe ESP8266 GPIOs; options presented.
  - Board: LoLin NodeMCU v3 now, ESP32 later. Blink + hello code written.
  - Blink/hello tested OK after CH340 driver rollback (see ISSUES.md). WiFi test (src/net/wifi_conn) written.
  - WiFi connect tested OK. ThingSpeak channel created (ID in secrets.h). Project pushed to GitHub (Hagos1999/IoTMetrologicalCentre). Phase 0 complete.
  - D-006 confirmed. Phase 1 DHT21 module + ThingSpeak uploader (src/net/thingspeak) written and tested OK.
  - Phase 2 SRF05 water level % (F3) tested OK. Uploader now takes 3 fields, omits stale ones.
