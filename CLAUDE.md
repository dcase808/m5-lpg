# M5 FuelTrim (m5-lpg)

OBD-II fuel trim logger for M5Stack Cardputer-Adv (ESP32-S3, 8 MB flash, no PSRAM) + CAN Unit.
Car: Dodge Journey 3.6 ERB V6 with AC STAG 300-6 QMAX+ LPG. Output: RPM x MAP maps for LPG tuning.

Start with `docs/ARCHITECTURE.md` (file map, data flow, invariants). Do not read the whole codebase, only the module the task touches.

## Commands

```sh
# Logic tests on PC (seconds)
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude src/obd_protocol.cpp src/fuel_trim.cpp test/test_core.cpp -o /tmp/t && /tmp/t
# Firmware (first build ~6 min, then ~10 s)
pio run -e m5cardputer_adv
```

After changing `include/web_ui.h`, check the JS with `node --check` (ready-made script in `.github/workflows/build.yml`).
Pushing to `main` runs tests, the build and `.bin` publishing to Releases in GitHub Actions.

## Rules

- User-facing text is Polish: do not translate it. Firmware and web UI use Polish without diacritics; README uses normal Polish. Code comments, commits and agent docs are English.
- Keep hardware-free logic in `fuel_trim`, `obd_protocol`, `auto_log.h` (no Arduino) and add tests for it.
- Sample filters exist twice: C++ (`SessionStats::addSample`) and JS (`accumulateRowsIntoGrid`). Change both, including thresholds and map bins.
- New `AppSettings` field: `config.h` (field + default), `settings_store.cpp` (load + save), and if user-editable also `web_portal.cpp` and `web_ui.h`.
- New CSV column: append at the end of the row, in `csvHeader()` and `formatCsvRow()`; old files must still open.
- Simulation and compilation are not a car test. State plainly what was not verified on the device.
