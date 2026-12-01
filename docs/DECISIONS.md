# Decisions log

| ID | Date | Decision | Why | Status |
|---|---|---|---|---|
| D-001 | 2026-12-01 | Secrets in include/secrets.h (git-ignored), template include/secrets_example.h | Keep credentials out of git | Done |
| D-002 | 2026-12-01 | Pin budget: 14 pins needed vs 9 usable on ESP8266. Options A / A+ / A* / C in PINMAP.md §3 | ESP8266 GPIO shortage | **Awaiting user choice** |
| D-003 | 2026-12-01 | Use ADS1115 for pH (if analog); else keep as spare analog input | 16-bit, frees A0 | Planned |
| D-004 | 2026-12-01 | MAX485 required for RS485 bus; check 5 V logic → RO needs divider/level shifter | ESP8266 has no RS485 PHY and is 3.3 V | Planned (may change under D-002 A+) |
| D-005 | 2026-12-01 | Board = LoLin NodeMCU v3 (PlatformIO `nodemcuv2`) for now; **migrate to ESP32 later** | User decision; ESP32 solves pin/UART shortage | Done |
| D-006 | 2026-12-01 | Interim: build Phases 1–5 on ESP8266 (8 pins, fits); defer relays + SIM800L to ESP32 | Avoid buying PCF8574/auto-dir RS485 for a board we'll replace | **Awaiting user confirmation** |
