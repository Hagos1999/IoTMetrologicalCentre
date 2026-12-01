# Progress

**CURRENT PHASE:** Phase 0 — Project setup + pin budget
**NEXT STEP:** Fill include/secrets.h with WiFi creds, upload & test WiFi connect (Phase 0 step 2); confirm D-006.
**BOARD:** LoLin NodeMCU v3 now → **ESP32 later** (D-005).

| Phase | Module | Status | Date | Notes |
|---|---|---|---|---|
| 0 | Project setup, memory files, pin budget, blink, WiFi test | In progress | 2026-12-01 | Board chosen (LoLin v3). Step 1 blink/hello Tested OK. Step 2 WiFi test coded, awaiting test |
| 1 | DHT21 → Serial → ThingSpeak (F1 temp, F2 humidity) | Not started | | Serial first, then upload (≥15 s) |
| 2 | HY-SRF05 → Serial → ThingSpeak (F3) | Not started | | Ask what it measures; echo needs divider |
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
