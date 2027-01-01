<p align="center"><img src="docs/img/logo.png" width="140" alt="Keycore OS logo"></p>

# Keycore OS

<p align="center"><img src="docs/photos/gallery/keycore5.jpg" width="300" alt="Keycore OS on the ES3C28P"></p>

<p align="center"><a href="docs/PHOTOS.md"><img src="https://img.shields.io/badge/Photos-View_gallery-00bcd4?style=for-the-badge" alt="Photos"></a></p>

<p align="center"><img src="docs/photos/gallery/keycore5.jpg" width="300" alt="Keycore OS on the ES3C28P"></p>

<p align="center"><a href="docs/PHOTOS.md"><img src="https://img.shields.io/badge/Photos-View_gallery-00bcd4?style=for-the-badge" alt="Photos"></a></p>

<p align="center"><img src="docs/photos/gallery/keycore5.jpg" width="300" alt="Keycore OS on the ES3C28P"></p>

<p align="center"><a href="docs/PHOTOS.md"><img src="https://img.shields.io/badge/Photos-View_gallery-00bcd4?style=for-the-badge" alt="Photos"></a></p>



[![build](https://github.com/keycoreossmartwatch/keycore-os/actions/workflows/build.yml/badge.svg)](https://github.com/keycoreossmartwatch/keycore-os/actions) [![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Website and browser installer: https://keycoreossmartwatch.github.io/keycore-os/**

A small, fast, private smartwatch OS written in C on LVGL 8.3. MIT licensed.

- **Keycore 1.5**: the ESP32-S3 build (`esp32s3/`), new in this release.
- **KeyCore OS 1.0**: the PineTime-targeted build and the SDL desktop simulator.

**No WiFi. No network code. No telemetry. No accounts.** You can verify it:
`./check.sh` greps the sources for network and telemetry code.


### Hardware Status

| Target / Board | Architecture | Status | Details |
| :--- | :--- | :--- | :--- |
| **ES3C28P** (2.8" 240x320, ESP32-S3 N16R8) | Xtensa LX7 | **Compatible (Tested)** | Tested on real hardware: display, touch, Bluetooth LE scan, clock, storage, and all apps. |
| **LilyGo T-Watch S3** (ESP32-S3) | Xtensa LX7 | **Port in progress** | Same SoC as the tested board. `t_watch_s3.h` is a skeleton (name, size, backlight pin). Display, touch and AXP2101 power code are not written. Untested. Contributors and testers welcome. |
| **Generic ESP32-S3** (2.8" SPI + FT6336) | Xtensa LX7 | **Build from source, untested** | Edit the pins in `esp32s3/boards/es3c28p.h` and rebuild. Hardware feedback welcome. |
| **PineTime** (nRF52832) | ARM Cortex-M4F | **In development** | Compiles for Cortex-M4F (351 KB flash, 59 KB static RAM, LVGL pool 39 KB) and runs on the SDL simulator. Hardware drivers (display, touch, BLE) are still needed; PRs welcome. `src/main_pinetime.c` is an old unused stub excluded from the build. |


> **Feedback & Bug Reports:** This is an active solo/indie project. If you test KeyCore OS on any of these boards and hit a bug, pin mismatch, or glitch, please open a GitHub Issue with your board details and logs so I can fix it!

> **Keycore 1.5 is out** (ESP32-S3 build). Release notes: [CHANGELOG.md](CHANGELOG.md)

> **T-Watch S3 owners:** a small bring-up tool is available (untested). Flash it and paste 15 serial lines in an issue: [docs/TWATCH-BRINGUP.md](docs/TWATCH-BRINGUP.md)

### [▶ Device list: boards, watches, processors and minimum specs (COMPATIBILITY.md)](COMPATIBILITY.md)

<details>
<summary><b>▶ List (click to open)</b></summary>

| Device / processor | Status |
|---|---|
| ES3C28P 2.8" 240x320, ESP32-S3 N16R8 | Tested on real hardware |
| LilyGo T-Watch S3 (ESP32-S3) | Same SoC as the tested board. Profile included, **port in progress: board profile skeleton, hardware layer wanted** |
| Generic ESP32-S3 + 2.8" SPI panel + FT6336 touch | Untested. Edit the pins in `esp32s3/boards/es3c28p.h` and rebuild |
| ESP32-S3 (Xtensa LX7, 240 MHz) | Tested |
| PineTime (nRF52832, Cortex-M4F) | Simulator and ARM compile check (351 KB flash, 59 KB RAM). Hardware layer wanted |
| Linux desktop (SDL2 simulator) | Tested |

Minimum specs and details: [COMPATIBILITY.md](COMPATIBILITY.md).
</details>

## Features

- Two launchers: Keycore Default (wheel) and Classic (tiles).
- Clock with alarm, stopwatch, torch, notes, calendar, calculator, themes, settings.
- Bluetooth LE scan showing device names, never raw MAC addresses.
- Games: KeyRUN (snake), 5098, Blocks, Pong, **Eco** (memory), **Ricochet** (bricks),
  **Tremor** (minesweeper), **Quad** (connect four against the watch).
- Seven languages: EN, ES, FR, PT, RU, ID, DE.
- PIN lock, brightness, manual time setting with fine trim (ms/day), storage screen
  with real chip data, power off.
- Error/recovery screen that shows the real reason for a crash.

## Build (ESP32-S3)

Requirements: ESP-IDF **v5.1.2**, Linux.

    git clone https://github.com/keycoreossmartwatch/keycore-os.git
    cd keycore-os
    ./setup.sh                 # fetches LVGL
    . ~/esp/esp-idf/export.sh  # adjust to your ESP-IDF path
    cd esp32s3
    idf.py set-target esp32s3
    idf.py build flash monitor

Board pin profiles are in `esp32s3/boards/`. Porting notes: `docs/PORTING.md`.
There are no prebuilt binaries yet; build from source.

## Simulator

    ./setup.sh
    make kos && ./kos          # SDL desktop simulator
    ./check.sh                 # telemetry grep + Cortex-M4F compile and size check

## Known limits

- The ES3C28P has no battery-backed RTC: after a total power loss the watch asks
  for the time. The crystal drifts about 0.5 to 2 s/day; the trim setting
  compensates after calibration. An external PCF8563 / DS3231 on the touch I2C bus
  is supported.
- The ES3C28P battery level is not measured (shows "USB"). Other boards use the
  profile's own battery source.
- No NTP and no time over BLE: Android does not send it, and iOS time sync is only logged.
- The prebuilt image in `docs/firmware/` is older: it does not save Eco, Ricochet, Tremor or Quad records. Build from source to get this.
- Power off uses deep sleep; the BOOT button wakes it, touch wake is not guaranteed.

## Reporting problems

Please open an issue on GitHub, or tell us where you found the project (Reddit or
Discord). Include your board, ESP-IDF version and the serial log. Bad news is
welcome: it makes the port better.

## Licence

MIT, see `LICENSE`. Third-party components: `THIRD_PARTY_LICENSES.md`. Contributing: `CONTRIBUTING.md`. Contributing: `CONTRIBUTING.md`. Contributing: `CONTRIBUTING.md`.
LilyGo, T-Watch, PineTime and Pine64 are trademarks of their owners; this project
is not affiliated with them.

## Build from source (ESP32-S3)

LVGL is not stored in this repository. Clone version 8.3.11 next to the sources, then build with ESP-IDF v5.1.2:

    git clone https://github.com/keycoreossmartwatch/keycore-os
    cd keycore-os
    git clone --depth 1 --branch v8.3.11 https://github.com/lvgl/lvgl.git lvgl
    cd esp32s3
    idf.py set-target esp32s3
    idf.py build
    idf.py -p /dev/ttyACM0 flash monitor

The pins in `esp32s3/boards/es3c28p.h` are for the ES3C28P. For another board, edit them first and read COMPATIBILITY.md.

## More from Keycore AMK
- [Keycore Proof](https://github.com/keycoreossmartwatch/keycore-proof): keeps evidence of firmware tests. Early version.

## Contact

keycoreossinfo@gmail.com
