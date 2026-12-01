# IoT Meteorological Centre (ESP8266 + PlatformIO + ThingSpeak)

## Goal
A weather/environment station on an ESP8266 (Arduino framework, PlatformIO) reading DHT21,
HY-SRF05 ultrasonic, pH (via ADS1115), RS485 anemometer + wind vane (via MAX485), driving a
4-channel relay and a SIM800L, and uploading readings to ThingSpeak.

**Read docs/PROGRESS.md, docs/PINMAP.md and docs/DECISIONS.md before doing anything.**
Also see docs/THINGSPEAK.md (field map) and docs/ISSUES.md (known problems/fixes).

**Hardware note:** LoLin NodeMCU v3 (ESP8266) for now; project WILL migrate to ESP32 later — keep sensor modules portable (no ESP8266-only APIs inside src/sensors where avoidable).

## Working rules
- Divide and conquer: ONE sensor/module per phase. Never generate the whole project at once.
- Write code ONLY for the current phase. No stubs, includes or lib_deps for future phases.
- Never guess hardware values (addresses, baud rates, registers, output types) — ask the user.
- Each phase: goal → wiring (update PINMAP.md) → STOP for wiring confirmation → ask needed
  facts → code → build/upload/test instructions + expected Serial output → troubleshooting
  → STOP until the user says "Phase X tested OK".
- After the user's OK: update PROGRESS.md, PINMAP.md, DECISIONS.md, THINGSPEAK.md, ISSUES.md
  as relevant, suggest a git commit message, preview the next phase in ONE line, and wait
  for "Next phase".

## Code rules
- platformio.ini: correct board, monitor_speed = 115200, lib_deps added only when needed.
- Secrets in include/secrets.h (git-ignored); template in include/secrets_example.h.
- One module per sensor in src/sensors/<name>.h/.cpp with begin() and read() returning a
  struct with a `valid` flag. main.cpp stays thin.
- Non-blocking millis() timing; no long delay() in loop().
- Serial debug prefixed with sensor name, e.g. `[DHT21] T=28.4C H=61.2%`.
- Handle failures (NaN, timeouts, Modbus errors) gracefully; never upload garbage.
