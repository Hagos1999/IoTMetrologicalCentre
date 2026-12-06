# Progress

**CURRENT PHASE:** Phase 7 — SIM800L (not started)
**NEXT STEP:** Wait for "Next phase" → Phase 7 SIM800L: no GPIOs left on ESP8266 (D-006) → decide ESP32 migration or alternative first. Pending: pH buffer calibration; set real LEVEL_EMPTY/FULL at install.
**BOARD:** LoLin NodeMCU v3 now → **ESP32 later** (D-005).

| Phase | Module | Status | Date | Notes |
|---|---|---|---|---|
| 0 | Project setup, memory files, pin budget, blink, WiFi test | **Done** | 2026-12-01 | Blink/hello + WiFi connect tested OK. ThingSpeak channel 3605293 created |
| 1 | DHT21 → Serial → ThingSpeak (F1 temp, F2 humidity) | **Done** | 2026-12-01 | DHT21 on D7, read 5 s, upload 20 s. Tested OK on ThingSpeak |
| 2 | HY-SRF05 → Serial → ThingSpeak (F3) | **Done** | 2026-12-01 | Water level %, TRIG D3, ECHO D8 via 1k/2k. Bench-tested with wall (100/20 cm) |
| 3 | ADS1115 + pH Y2501 → ThingSpeak (F4) | **Done (partial)** | 2026-12-02 | Hardware OK (ADS1115 0x48, 5k/10k divider, HW-828 offset zeroed 2.50 V). Probe weak (~60% slope) + drifting; approx calib soda/vinegar. **Needs buffers / new probe** |
| 4 | RS485 + Anemometer (Modbus RTU) → ThingSpeak (F5 m/s) | **Done** | 2026-12-03 | SN-3000-FSJT-N01, 4800 8N1, reg 0x0000 = m/s×10; re-addressed 1→2. Tested OK |
| 5 | Wind vane on same RS485 bus → ThingSpeak (F6 deg + label) | **Done** | 2026-12-03 | SN-3000-FXJT-N01 addr 1, regs 0x0000 sector 0-7 / 0x0001 deg; 500 ms gap after anemometer poll. Tested OK |
| 6 | 4-channel relay (F7 bitmask) | **Done (2 of 4 ch)** | 2026-12-03 | R1 D3 refill: ON <20 %, OFF at 100 %, fail-safe OFF if level stale 30 s. R2 D4 held OFF. IN3/4 need ESP32. Tested OK |
| 7 | SIM800L | **7a Done, 7b in test** | 2026-12-06 | 7a: AT/SIM/CSQ 26/registered OK on 2x18650 (3.98 V). 7b: TinyGSM SMS commands (owner-only). Calls + GPRS later |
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
- **2026-12-02**
  - Phase 3: ADS1115 + HW-828 pH board working. TRIG moved D3→D0 (boot fix). Approx pH calib (soda 8.3 @3.84 V, vinegar 2.5 @4.40 V); probe drifts (soda read ~11). Marked partial, moved on.
- **2026-12-03**
  - Phase 4: RS485 found after fixing module 5 V wire. Anemometer module (src/sensors/anemometer) → F5. Spin test + datasheet confirmed ×10 scaling.
  - Phase 5: wind vane module (src/sensors/wind_vane) → F6 on same bus/module. Anemometer re-addressed to 2 (one-time SET_ANEMOMETER_ADDRESS flag). Vane timed out when polled straight after anemometer → 500 ms gap fixed it. Both tested OK on ThingSpeak.
  - Phase 6: relay module (src/actuators/relay) on D3/D4, active LOW, VCC 3V3 + JD-VCC VU (jumper removed). Refill hysteresis on R1 tested OK. Status-LED blink removed (D4 = IN2). F7 = relay bitmask.
- **2026-12-05/06**
  - Phase 7a: SRF05 moved to 1-pin mode on D8 to free D0 (SRF05 now failing — parked). SIM800L on D4 (RX) / D0 (TX via 10k/20k). AT debug console worked, then module boot-looped (LED 9 blinks + pause): 4.5 V PSU via 1N5408 browned out on 2 A bursts. Fixed with 2x 18650 in parallel direct to SIM800L → registered, CSQ 26, 3.98 V.
  - Phase 7b: TinyGSM SMS command module (src/comms/sms_control) written.
