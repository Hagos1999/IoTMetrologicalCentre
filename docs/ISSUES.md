# Issues & fixes

| Date | Module | Problem | Cause | Fix |
|---|---|---|---|---|
| 2026-12-01 | USB / CH340 | Upload fails: `PermissionError(13, 'A device attached to the system is not functioning', 31)` | CH340 Windows driver 3.9.2024.9 incompatible with clone CH340 on LoLin v3 | Rolled back driver to 3.5/3.4 via Device Manager → upload OK |
