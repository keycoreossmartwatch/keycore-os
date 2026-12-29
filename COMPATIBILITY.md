# Devices, processors and minimum specs

Status words: **Tested** = run on real hardware by the author. **Ready for testers** =
board profile included, same SoC as a tested board, not yet run on that exact device.
**Compile-checked** = builds and fits in memory, no hardware layer yet.

## Devices

| Device | SoC | Status | Notes |
|---|---|---|---|
| ES3C28P 2.8" 240x320 | ESP32-S3 N16R8 | **Tested** | Display, touch, BLE scan, clock, storage, all apps. Profile `esp32s3/boards/es3c28p.h` |
| LilyGo T-Watch S3 | ESP32-S3 | **port in progress: board profile skeleton, hardware layer wanted** | Profile `t_watch_s3.h`. Pins were written from memory: compare with LilyGo's `utilities.h`. The AXP2101 power chip is not implemented yet. Please report results |
| Generic ESP32-S3 + 2.8" SPI panel + FT6336 | ESP32-S3 | Untested, build from source | Edit the pins in `esp32s3/boards/es3c28p.h` |
| PineTime | nRF52832 (Cortex-M4F) | In Development | Builds for Cortex-M4F and fits in memory. Needs a hardware layer (display, touch, BLE drivers). Contributions welcome, see `docs/PORTING.md` |
| Linux PC | x86-64 | **Tested** | SDL2 simulator (`make kos && ./kos`) |

## Processors

| Processor | Status |
|---|---|
| ESP32-S3 (Xtensa LX7, dual core, 240 MHz) | **Tested** (revision v0.2, ESP-IDF 5.1.2) |
| ARM Cortex-M4F (nRF52832 class) | Compile-checked |
| Other chips | LVGL 8.3 is portable and the hardware access is isolated in `hal.h`. Reports welcome |

## Memory and storage

Reference configuration (the one that was measured):

| | ESP32-S3 build |
|---|---|
| CPU | ESP32-S3, 240 MHz |
| Flash | 16 MB (firmware image is about 1.0 MB, 6 MB app partition) |
| PSRAM | 8 MB octal |
| Free after boot | about 262 KB internal RAM, about 8 MB PSRAM |
| Screen | 240x320 (or 240x240), capacitive touch |

Recommended: the reference configuration. Smaller configurations have not been
measured yet. Because the image is about 1 MB, a smaller flash only needs a custom
partition table. Reports welcome.

| | Cortex-M build (compile-checked) |
|---|---|
| CPU | Cortex-M4F |
| Flash | 512 KB class (351 KB used) |
| RAM | 64 KB class (59 KB static + 4 KB stack, LVGL pool 39 KB) |
| Screen | 240x240 |

Simulator: Linux, gcc, SDL2.

## Tell us what happened

Ran it on another board or watch, good or bad? Open an issue (template included) or
write where you found the project. Include board, ESP-IDF version and serial log.
