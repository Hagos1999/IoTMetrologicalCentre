# Issues & fixes

| Date | Module | Problem | Cause | Fix |
|---|---|---|---|---|
| 2026-12-01 | USB / CH340 | Upload fails: `PermissionError(13, 'A device attached to the system is not functioning', 31)` | CH340 Windows driver 3.9.2024.9 incompatible with clone CH340 on LoLin v3 | Rolled back driver to 3.5/3.4 via Device Manager → upload OK |
| 2026-12-01 | WiFi | Loops `status=7` → `status=1` → "Timeout, retrying", never connects | status 1 = WL_NO_SSID_AVAIL: SSID not visible (hotspot off/asleep, 5 GHz, name mismatch) | Turn hotspot on, 2.4 GHz / "maximise compatibility", exact SSID → connects |
| 2026-12-01 | SRF05 / boot | Board stuck after ROM garbage, no `[SYS]` line | SRF05 TRIG input pulls GPIO0 (D3) LOW at power-up → ESP8266 enters flash mode | Moved TRIG to D0 (GPIO16, no boot role); MAX485 DE/RE takes D3 in Phase 4 |
