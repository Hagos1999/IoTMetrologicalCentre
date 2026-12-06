# Pin map (single source of truth)

Board: **LoLin NodeMCU v3** (ESP-12E, PlatformIO `nodemcuv2`). **Will migrate to ESP32 later** — this map is for the ESP8266 interim build.
LoLin v3 note: the `VU` pin outputs USB 5 V (handy for 5 V sensors); `3V3` pins are regulator output.

## 0. Interim plan on ESP8266 (proposed, D-005)
Phases 1–5 need DHT21 1 + SRF05 2 + I2C 2 + MAX485 3 = **8 pins ≤ 9** → fits with no extra parts.
Relays (Phase 6) and SIM800L (Phase 7) are deferred to the ESP32 build, or done via Option A+ if needed sooner.

## 1. ESP8266 GPIO inventory (NodeMCU / D1 mini)

| Label | GPIO | Usable? | Boot constraint / notes |
|---|---|---|---|
| D0 | 16 | Yes | No interrupts/PWM/I2C; fine for plain digital I/O |
| D1 | 5 | **Safe** | Default I2C SCL |
| D2 | 4 | **Safe** | Default I2C SDA |
| D3 | 0 | Careful | Must be HIGH at boot (LOW = flash mode). Has pull-up. |
| D4 | 2 | Careful | Must be HIGH at boot. Onboard LED (active LOW). |
| D5 | 14 | **Safe** | |
| D6 | 12 | **Safe** | |
| D7 | 13 | **Safe** | |
| D8 | 15 | Careful | Must be LOW at boot. Has pull-down. |
| TX | 1 | No* | UART0 TX = USB debug Serial |
| RX | 3 | No* | UART0 RX = USB upload/Serial input |
| A0 | ADC | Analog only | 1 channel, 0–1 V chip / 0–3.2 V on NodeMCU divider |
| SD2/SD3 | 9/10 | No | Flash pins |

**Usable digital pins: 9** (6 safe + 3 boot-sensitive). Hardware UART for peripherals: none spare.

## 2. Pins required (all phases)

| Module | Pins | Notes |
|---|---|---|
| DHT21 | 1 | Data (pull-up) |
| HY-SRF05 | 2 | TRIG + ECHO (ECHO 5 V → divider) |
| 4-ch relay | 4 | |
| ADS1115 (I2C) | 2 | SDA/SCL |
| MAX485 | 3 | DI, RO, DE+RE tied |
| SIM800L | 2 | TX/RX (SoftwareSerial) |
| **Total** | **14** | **5 more than the 9 available → OVER BUDGET** |

## 3. Options (user to choose — see DECISIONS.md D-002)

| Option | Change | Pins needed | Fits 9? | Extra cost |
|---|---|---|---|---|
| A | PCF8574 I2C expander for relays (shares I2C with ADS1115) | 10 | No (1 short) | PCF8574 |
| A+ | A + auto-direction RS485 module instead of MAX485 (no DE/RE pin) | 9 | Yes, uses all 3 boot pins, zero spare | PCF8574 + auto-dir RS485 |
| A* | A + SRF05 ECHO on GPIO3 (RX), Serial in TX-only mode | 10 (uses RX) | Yes, zero spare | PCF8574 only. Risk: upload contention on RX, no Serial input |
| C | **Move to ESP32** (3 HW UARTs, ~20+ GPIOs, many ADCs) | 14 | Yes, lots spare | ESP32 board (cheap) |

### Proposed allocation for Option A+ (if chosen)

| Module | Module pin | GPIO | Label | Voltage | Notes |
|---|---|---|---|---|---|
| I2C bus (ADS1115, PCF8574) | SCL | 5 | D1 | 3.3 V | 4.7k pull-ups (often on modules) |
| I2C bus (ADS1115, PCF8574) | SDA | 4 | D2 | 3.3 V | |
| RS485 auto-dir | RXD→ESP | 14 | D5 | 3.3 V | Level-shift if module is 5 V |
| RS485 auto-dir | TXD←ESP | 12 | D6 | 3.3 V | |
| SIM800L | TXD→ESP | 13 | D7 | 2.8 V out | OK into ESP |
| SIM800L | RXD←ESP | 15 | D8 | divider → ~2.8 V | TX idles HIGH only after boot; pull-down keeps LOW at boot ✔ (verify SIM800L doesn't pull it up) |
| DHT21 | DATA | 0 | D3 | 3.3 V | 10k pull-up keeps D3 HIGH at boot ✔ |
| HY-SRF05 | TRIG | 2 | D4 | 3.3 V drive OK | HIGH at boot just fires a harmless ping |
| HY-SRF05 | ECHO | 16 | D0 | 5 V → divider (1k/2k) → 3.3 V | |
| Relays 1–4 | IN1–IN4 | PCF8574 P0–P3 | — | | PCF8574 powers up HIGH → good for active-LOW relays (no click at boot) |
| ADS1115 | A0 | — | — | | pH input (Phase 3) |

Free GPIOs under A+: **none** (A0 analog pin free).

## 4. Power notes (for later phases)
- SIM800L: separate 3.7–4.2 V supply, ≥2 A bursts, 1000 µF + 100 nF near module, common GND.
- HY-SRF05, relays, RS485 sensors: 5 V / sensor-specified supply; common GND with ESP.

## 5. ACTIVE interim allocation (D-006, ESP8266, Phases 1–5)

| Phase | Module | Module pin | GPIO | Label | Voltage | Notes | Status |
|---|---|---|---|---|---|---|---|
| 1 | DHT21 (AM2301) | VCC | — | 3V3 | 3.3 V | DHT21 works 3.3–5.5 V | **Tested OK** |
| 1 | DHT21 (AM2301) | GND | — | GND | | | **Tested OK** |
| 1 | DHT21 (AM2301) | DATA | 13 | D7 | 3.3 V | 10k pull-up DATA→3V3 (skip if module has one) | **Tested OK** |
| 2 | HY-SRF05 | VCC | — | VU | 5 V | USB 5 V from LoLin VU pin | **Tested OK** |
| 2 | HY-SRF05 | GND | — | GND | | Common ground | **Tested OK** |
| 2 | HY-SRF05 | TRIG | 16 | D0 | 3.3 V drive OK | Moved from D3: SRF05 TRIG pulled GPIO0 LOW → no boot | **Tested OK** |
| 2 | HY-SRF05 | ECHO | 15 | D8 | 5 V → 1k/2k divider → 3.3 V | ECHO idles LOW, 2k to GND keeps D8 LOW at boot ✔ | **Tested OK** |
| 2 | HY-SRF05 | OUT | — | — | | Not connected | — |
| 3 | ADS1115 | VDD | — | 3V3 | 3.3 V | 3.3 V supply → I2C at 3.3 V, no level shifter; inputs max VDD+0.3 V | **Tested OK** |
| 3 | ADS1115 | GND | — | GND | | Common ground | **Tested OK** |
| 3 | ADS1115 | SCL | 5 | D1 | 3.3 V | Module pull-ups usually fitted | **Tested OK** |
| 3 | ADS1115 | SDA | 4 | D2 | 3.3 V | | **Tested OK** |
| 3 | ADS1115 | ADDR | — | GND | | I2C address 0x48 (confirm with I2C scan) | **Tested OK** |
| 3 | ADS1115 | ALRT | — | — | | Not connected | — |
| 3 | ADS1115 | A0 | — | — | ≤ 3.3 V | From pH Po via 5k (top) / 10k (bottom) divider, ×2/3 | **Tested OK** |
| 3 | HW-828 pH board | V+ | — | VU | 5 V | | **Tested OK** |
| 3 | HW-828 pH board | G | — | GND | | | **Tested OK** |
| 3 | HW-828 pH board | Po | — | divider → ADS A0 | 0–5 V | Never direct to ADS (VDD 3.3 V) | **Tested OK** |
| 3 | HW-828 pH board | Do, To | — | — | | Not connected | — |
| 4 | TTL↔RS485 auto-dir module | VCC | — | VU (5 V USB) | 5 V | TXD→D5 may be 5 V logic: measure; add 1k/2k divider if >3.6 V | **Tested OK** |
| 4 | TTL↔RS485 auto-dir module | GND | — | GND | | | **Tested OK** |
| 4 | TTL↔RS485 auto-dir module | TXD | 14 | D5 | 3.3 V | Module out → ESP RX (SoftwareSerial) | **Tested OK** |
| 4 | TTL↔RS485 auto-dir module | RXD | 12 | D6 | 3.3 V | ESP TX → module in | **Tested OK** |
| 4 | TTL↔RS485 auto-dir module | A+ / B− | — | anemometer yellow / blue | RS485 | Modbus addr 2 | **Tested OK** |
| 5 | Wind vane (same bus) | A+ / B− | — | vane yellow / blue, parallel with anemometer | RS485 | Modbus addr 1; brown/black to same 10–30 V PSU, common GND | **Tested OK** |
| 4 | TTL↔RS485 auto-dir module | Earth | — | external PSU (−) | | Optional, short bench cable can skip | **Tested OK** |
| 4 | Anemometer SN-3000-FSJT-N01 | brown / black | — | ext PSU + / − | 10–30 V DC | PSU − tied to ESP GND | **Tested OK** |

| 6 | 4-ch relay board (active LOW) | IN1 | 0 | D3 | 3.3 V | Relay 1 = water-level rule. Board's opto LED pulls IN HIGH → D3 HIGH at boot ✔, relay OFF | **Tested OK** |
| 6 | 4-ch relay board | IN2 | 2 | D4 | 3.3 V | **Freed in Phase 7** — IN2 disconnected (user uses IN1 only); D4 → SIM800L | — |
| 6 | 4-ch relay board | VCC | — | 3V3 | 3.3 V | Opto side at 3.3 V so a 3.3 V HIGH fully turns the relay OFF | **Tested OK** |
| 6 | 4-ch relay board | JD-VCC | — | VU (5 V) | 5 V | Remove VCC–JD-VCC jumper; relay coils from 5 V | **Tested OK** |
| 6 | 4-ch relay board | GND | — | GND | | | **Tested OK** |
| 6 | 4-ch relay board | IN3 / IN4 | — | not connected | | No pins left on ESP8266 (ESP32 later) | — |

| 7 | HY-SRF05 (1-pin mode) | TRIG (trigger + echo) | 15 | D8 | 5 V ↔ 3.3 V | Sensor TRIG —1k— D8 —2k— GND (reuse existing ECHO divider; works both directions). ECHO pin unconnected | **Wiring proposed** |
| 7 | HY-SRF05 (1-pin mode) | OUT (mode) | — | GND | | Tie to GND = single-pin mode (SRF05 convention; verify on HY clone) | **Wiring proposed** |
| 7 | SIM800L (red mini) | TXD | 2 | D4 | 2.8 V out | → ESP RX (SoftwareSerial, needs interrupt pin; D0 has none). Idles HIGH → D4 HIGH at boot ✔ | **Tested OK** |
| 7 | SIM800L (red mini) | RXD | 16 | D0 | 3.3 → ~2.2 V | D0 —10k— SIM RXD —20k— GND (SIM RXD must stay < 2.8 V) | **Tested OK** |
| 7 | SIM800L (red mini) | VCC / GND | — | 2x 18650 in parallel (3.7–4.2 V), direct, no diode | 3.7–4.2 V | Optional 1000 µF at module. **Never** from 3V3/VU. GND to ESP GND | **Tested OK** |
| 7 | SIM800L (red mini) | RST | — | not connected | | Internal pull-up | — |

Spare pins: none (A0 only).
