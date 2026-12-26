# Architecture

## Files

| File | Role |
|---|---|
| `src/main.cpp` | Loop, keyboard, `serviceTelemetry()` (CAN + logging + screen) |
| `src/can_obd.cpp` | TWAI driver, state machine: listen, ECU probing, PID polling, DTC, DEMO simulation |
| `src/obd_protocol.cpp` | Pure: frames, PID decoding, ISO-TP, DTC codes and descriptions |
| `src/fuel_trim.cpp` | Pure: mixture assessment, sample filters, 12x10 map, CSV row, filenames |
| `include/auto_log.h` | Pure: when auto-logging starts and stops |
| `src/data_logger.cpp` | SD / LittleFS, CSV sessions, time, chart history, live stats |
| `src/web_portal.cpp` | WiFi AP, captive portal, `/api/*` |
| `include/web_ui.h` | Whole web page (HTML + CSS + JS) in one string, including CSV file analysis |
| `src/display_ui.cpp` | 240x135 screen, 4 pages |
| `src/settings_store.cpp` | Settings in NVS |
| `test/test_core.cpp` | Tests of the pure modules |

## Data flow

`CanObd::update` -> `TelemetryData` -> `classifyMixture` -> `DataLogger::update` (CSV, history, map) -> screen / `/api/live`.

Everything runs in one thread. A long operation in an HTTP handler stops sampling, so file download calls `serviceTelemetry()` between chunks.

## Invariants

**Auto-logging**
- A manual stop (`userStop`) holds off auto-logging until a manual start or the engine is off > 15 s. Keyboard and web must use `userStart` / `userStop`.
- Engine running = an actual RPM reading > 200. Ignition on is not enough.
- After a storage error: 10 s pause, then remount, never while a file is being sent.
- Starting a log does not clear the live map. Only "Zeruj mape" or a restart does.

**Time**
- `millis()` read during a loop pass can be later than `nowMs`. Compute differences with `fuel::elapsedSince`.
- Filenames use the phone's local time, the `iso_time` column is UTC. Without phone sync: `jazda_0001.csv`.

**CAN**
- Transmitting at the wrong speed disturbs the car's bus. AUTO listens first (`ST_LISTEN`) and transmits only at a speed not contradicted by traffic.
- When the ECU is lost, `clearLiveData()` drops readings so stale values never reach the log.

**DTC**
- An empty list means "no codes" only with `storedOk` / `pendingOk`. No reply or a refusal means "not read".
- An interrupted command must be cancelled (`failDtc`), so a clear cannot run after a reconnect.

**DEMO**
- Separate stats and `demo_*.csv` files, manual logging only. Nothing from DEMO may reach real data.

**Map grid**
- Grid points match the STAG map: 500-6000 RPM every 500, 0.1-1.0 bar every 0.1 (every 2nd STAG column, on the user's request). A sample goes to the nearest point. Defined in `fuel_trim.h` and `web_ui.h`; both must match.

**Browser analysis**
- Averages are computed separately for PB (petrol) and LPG. An empty or failed file clears the previous result.
- Files from older firmware may have `elapsed_ms` near 2^32 in the first row; `parseDriveCsv` corrects it.

## Known, not fixed

- If the engine ECU misses the probe but another one (e.g. transmission) replies, the program sticks to the wrong ECU and shows no trims. `drainForPid` filters out `0x7E8` frames, so the switch in `applyDecodedPid` is unreachable. Workaround: restart.
- On a fully silent bus AUTO still tries 500k and 250k. For the Dodge, prefer a fixed 500 kbps.
- The keyboard does not respond during a file download.
- Fixes from commit `1f8d605` were checked with tests and simulation, not in the car (as of 2026-12-26).
