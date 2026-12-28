## Changelog

### KeyCore OS 1.5 — ESP32-S3 Release

#### Hardware & System
* **ESP-IDF 5.1.2 port (`esp32s3/`):** Added board profiles for `es3c28p`, `t_watch_s3` (Beta), and `generic_2_8`.
* **Verified on real hardware:** Tested on **ES3C28P** (2.8" 240x320, ESP32-S3 N16R8) covering display, touch, Bluetooth LE, clock, and storage.
* **Ghost-free touch navigation:** Filtered false touches and added a persistent bottom back arrow.
* **Fault recovery screen:** Catches and reports real crashes (`panic`, `watchdog`, `brownout`, `PSRAM`, and `NVS`).
* **Power management:** Added software power-off in Settings (wake the board with the `BOOT` button).

#### Connectivity, Time & Privacy
* **Privacy-first Bluetooth LE scan:** Lists readable device names instead of raw MAC addresses, with a pairing prompt.
* **Precision clock & RTC:** Manual time setup (first-boot wizard and Settings), fine drift trim in `ms/day`, cold-start prompt after power loss, and optional external RTC support (`PCF8563` / `DS3231`).
* **Transparent storage view:** Displays real flash/chip metrics with zero telemetry.

#### Apps & Games
* **New apps:** Calculator, Eco (memory), Ricochet (brick breaker), Tremor (minesweeper), and Quad (Connect Four vs. the device).
* **Updated controls:** Added touch support to `5098` and `Blocks`.

---

### KeyCore OS 1.0 — Initial Release (PineTime / SDL Simulator)
* First public build with SDL simulator support and ARM Cortex-M4F compile verification (hardware drivers for display, touch, and BLE open for contributions).
