# Third-party software

Keycore OS itself is MIT (see `LICENSE`). It is built with, but does not copy
into this repository, the following projects. Their licence texts live in
their own repositories and ship with their sources.

| Project | Used for | Licence |
|---|---|---|
| LVGL 8.3 (lvgl.io) | Graphics / UI toolkit (fetched by `setup.sh`, not committed) | MIT |
| ESP-IDF 5.1.2 (Espressif) | ESP32-S3 SDK, drivers, bootloader | Apache-2.0 |
| FreeRTOS (inside ESP-IDF) | Task scheduler | MIT |
| NimBLE / Apache Mynewt (inside ESP-IDF) | Bluetooth LE host stack | Apache-2.0 |

If you redistribute a compiled firmware image, include the licence notices of
the components above as required by their licences.

No code from GPL projects (for example InfiniTime) is used. Drivers are written
from public datasheets; see `docs/PORTING.md`.

## Trademarks

"LilyGo" and "T-Watch" belong to their owners, "PineTime" and "Pine64" to
Pine64. They are named only to describe hardware compatibility. This project is
not affiliated with or endorsed by them.

## Fonts and icons

`src/kf*.c` and `src/kic*.c` are bitmap font and icon data compiled into the firmware.
If you generated them from a font with its own licence, add that licence here
before redistributing binaries.

## Fonts and icons

`src/kf*.c` and `src/kic*.c` are bitmap font and icon data compiled into the firmware.
If you generated them from a font with its own licence, add that licence here
before redistributing binaries.

## Fonts and icons

`src/kf*.c` and `src/kic*.c` are bitmap font and icon data compiled into the firmware.
If you generated them from a font with its own licence, add that licence here
before redistributing binaries.

## Hardware data used for the T-Watch S3 bring-up tool
- LilyGoLib (https://github.com/Xinyuan-LilyGO/LilyGoLib), MIT, Copyright (c) 2025 Xinyuan-LilyGO Electronics: pin numbers (data only).
- XPowersLib (https://github.com/lewisxhe/XPowersLib), MIT: AXP2101 I2C address and register map (data only). No source code was copied.
