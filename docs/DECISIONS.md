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
