# Decisions log

| ID | Date | Decision | Why | Status |
|---|---|---|---|---|
| D-001 | 2026-12-01 | Secrets in include/secrets.h (git-ignored), template include/secrets_example.h | Keep credentials out of git | Done |
| D-002 | 2026-12-01 | Pin budget: 14 pins needed vs 9 usable on ESP8266. Options A / A+ / A* / C in PINMAP.md §3 | ESP8266 GPIO shortage | Resolved by D-006 (interim) + D-005 (ESP32 later) |
| D-003 | 2026-12-01 | Use ADS1115 for pH (if analog); else keep as spare analog input | 16-bit, frees A0 | Planned |
| D-004 | 2026-12-01 | MAX485 required for RS485 bus; check 5 V logic → RO needs divider/level shifter | ESP8266 has no RS485 PHY and is 3.3 V | Planned (may change under D-002 A+) |
| D-005 | 2026-12-01 | Board = LoLin NodeMCU v3 (PlatformIO `nodemcuv2`) for now; **migrate to ESP32 later** | User decision; ESP32 solves pin/UART shortage | Done |
| D-006 | 2026-12-01 | Interim: build Phases 1–5 on ESP8266 (8 pins, fits); defer relays + SIM800L to ESP32 | Avoid buying PCF8574/auto-dir RS485 for a board we'll replace | **Confirmed 2026-12-01** |
| D-007 | 2026-12-01 | DHT21 on D7 (GPIO13), 10k pull-up; read every 5 s; upload last fresh valid reading every 20 s via HTTP GET | D7 not boot-sensitive; free tier ≥15 s | Done |
| D-008 | 2026-12-01 | SRF05 = water level %, sensor above water pointing down. level% = (EMPTY−d)/(EMPTY−FULL)×100, clamped; EMPTY=100 cm, FULL=20 cm (bench values, set real ones at install). Median of 3 pings, DHT temp compensation. Stale fields omitted from upload | User wants % ; robust readings | Done — **update EMPTY/FULL at installation** |
| D-009 | 2026-12-01 | SRF05 TRIG D3 → D0; MAX485 DE/RE planned on D3 instead of D0 | TRIG pulled GPIO0 LOW at boot; MAX485 DE/RE inputs don't pull | Done |
| D-010 | 2026-12-02 | pH: ADS1115 A0, divider 5k/10k (gain 1.5), two-point calib {pHa,Va,pHb,Vb}; approx soda/vinegar; upload on but flagged | No buffers available; hardware verified | Done — **recalibrate with 6.86/4.00 buffers** |
| D-011 | 2026-12-02 | RS485 via auto-direction TTL↔RS485 module (VCC/TXD/RXD/GND) instead of MAX485; no DE/RE pin, D3 left free | User's module; avoids boot-pin risk | Done |
| D-012 | 2026-12-03 | Use 4-20ma/ModbusMaster library instead of hand-written Modbus code | Well-tested, portable to ESP32 | Done |
| D-013 | 2026-12-03 | Anemometer + vane share one RS485 bus/module; anemometer moved to addr 2 (reg 0x07D0, FC06), vane stays addr 1 | Vane datasheet: FC03 only, no address register; anemometer documents one | Done |
| D-014 | 2026-12-03 | F5 = wind speed m/s; F6 = direction degrees (label only on Serial); Beaufort (anemometer reg1, undocumented) not used | Keep F7/F8 free; derive Beaufort/label from values later | Done |
| D-015 | 2026-12-03 | Phase 6 on ESP8266 with 2 relays: IN1 D3, IN2 D4 (both HIGH-at-boot pins, active-LOW board keeps them HIGH); VCC 3V3, JD-VCC VU; status-LED blink dropped | User chose 2 relays now instead of PCF8574/ESP32; 3V3 VCC so 3.3 V HIGH fully turns relay off | Done |
| D-016 | 2026-12-03 | R1 refill rule: ON <20 %, OFF >=100 %, hold between; OFF if no valid level for 30 s. F7 = relay bitmask | Hysteresis avoids chatter; never run pump blind | Done |
| D-017 | 2026-12-05 | Free pins for SIM800L: drop relay IN2 (D4) + SRF05 1-pin mode on D8 (frees D0). SIM TXD→D4, D0→10k/20k→RXD | No new parts; D0 has no interrupt so it is TX | Done (SRF05 1-pin failing, revisit) |
| D-018 | 2026-12-06 | SIM800L power = 2x 18650 parallel direct; SMS via TinyGSM init + own verbose send; allowed numbers = ALERT_PHONE_NUMBER (primary) + optional OWNER_PHONE_2/3 (last 9 digits); inbox polled every 5 s; delivery reports on. ON/OFF = manual mode until AUTO (no stale fail-safe in manual) | Diode supply browned out; polling more robust than URCs | Done |
| D-019 | 2026-12-06 | 7c: ring primary owner when DHT21 T > 30.0 C; re-arm < 29.0 C; min 30 min between calls; 25 s ring then ATH (missed call = alert, free for owner). No start-up SMS | User wants call alert only for heat; save credit | Done |
| D-020 | 2026-12-06 | 7d: WiFi first; after 3 failed WiFi uploads use GPRS (TinyGSM, plain HTTP) every 5 min; retest WiFi every 5 min. Switch on upload failure, not WiFi link state | Router can be connected with no internet | Done |
| D-021 | 2026-12-06 | Moving averages (5 s reads): T/H 6, level 5, pH 10, wind 6, vane 6 (vector/circular). Averaged values used for upload, SMS, relay and alarms; raw also logged. Wind alarm call >= 6.5 m/s avg, re-arm < 5.5, 30 min gap per alarm | Smoother, fewer false alarms from gusts/noise | Done |
