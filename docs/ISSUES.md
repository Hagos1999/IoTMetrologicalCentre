# Issues & fixes

| Date | Module | Problem | Cause | Fix |
|---|---|---|---|---|
| 2026-12-01 | USB / CH340 | Upload fails: `PermissionError(13, 'A device attached to the system is not functioning', 31)` | CH340 Windows driver 3.9.2024.9 incompatible with clone CH340 on LoLin v3 | Rolled back driver to 3.5/3.4 via Device Manager → upload OK |
| 2026-12-01 | WiFi | Loops `status=7` → `status=1` → "Timeout, retrying", never connects | status 1 = WL_NO_SSID_AVAIL: SSID not visible (hotspot off/asleep, 5 GHz, name mismatch) | Turn hotspot on, 2.4 GHz / "maximise compatibility", exact SSID → connects |
| 2026-12-01 | SRF05 / boot | Board stuck after ROM garbage, no `[SYS]` line | SRF05 TRIG input pulls GPIO0 (D3) LOW at power-up → ESP8266 enters flash mode | Moved TRIG to D0 (GPIO16, no boot role); MAX485 DE/RE takes D3 in Phase 4 |
| 2026-12-02 | pH | Po ≈5 V in both vinegar and soda, 0.17 V gap | Offset pot far off → op-amp near rail | Short BNC centre↔shell, turn offset pot to Po=2.50 V |
| 2026-12-02 | pH | After zeroing: soda 3.84 V, vinegar 4.40 V (0.56 V gap, ~60% slope); soda later read pH ~11 and climbing | Weak/dry/aged probe drifting | Soak probe; calibrate with real buffers; replace probe if drift persists. **Open** |
| 2026-12-03 | RS485 | Sensor never answered (all bauds/addresses); module TXD LED blinked, RXD dark or showing inverted echo | **No 5 V reaching the TTL↔RS485 module VCC** — the VU/5 V connection failed a continuity test | Fixed the 5 V wire → found at addr 1, 4800 baud. **Lesson: continuity-test power wires first** |
| 2026-12-03 | RS485 | Vane `read FAILED: timeout` with both sensors on bus; each works alone | Vane polled immediately after anemometer reply, misses the request | Poll vane 500 ms after anemometer (RS485_GAP_MS, non-blocking) |
| 2026-12-05 | SIM800L | Answered AT briefly, then silent; LED blinks ~9x, pause, repeats; once died mid-reply | Boot-loop brownout: 4.5 V PSU through 1N5408 drops ~1 V on 2 A TX bursts → < 3.4 V. (1N4007/1N5399 same or worse; need Schottky) | Powered from 2x 18650 in parallel directly → stable 3.98 V, registered. **Lesson: SIM800L needs a stiff 3.7–4.2 V source, no silicon diode** |
