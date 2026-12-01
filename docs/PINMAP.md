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
| 2 | HY-SRF05 | TRIG | 16 | D0 | 3.3 V drive OK | Moved from D3: SRF05 TRIG pulled GPIO0 LOW → no boot | **Moved, retest** |
| 2 | HY-SRF05 | ECHO | 15 | D8 | 5 V → 1k/2k divider → 3.3 V | ECHO idles LOW, 2k to GND keeps D8 LOW at boot ✔ | **Tested OK** |
| 2 | HY-SRF05 | OUT | — | — | | Not connected | — |
| 3 | ADS1115 | VDD | — | 3V3 | 3.3 V | 3.3 V supply → I2C at 3.3 V, no level shifter; inputs max VDD+0.3 V | **Wiring proposed** |
| 3 | ADS1115 | GND | — | GND | | Common ground | **Wiring proposed** |
| 3 | ADS1115 | SCL | 5 | D1 | 3.3 V | Module pull-ups usually fitted | **Wiring proposed** |
| 3 | ADS1115 | SDA | 4 | D2 | 3.3 V | | **Wiring proposed** |
| 3 | ADS1115 | ADDR | — | GND | | I2C address 0x48 (confirm with I2C scan) | **Wiring proposed** |
| 3 | ADS1115 | ALRT | — | — | | Not connected | — |
| 3 | ADS1115 | A0 | — | — | ≤ 3.3 V | pH board output (pending pH board details) | Pending |

Reserved for later phases: D5/D6 + D3 (DE/RE) = MAX485 (Phase 4). Spare: D4 (onboard LED).
