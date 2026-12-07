# Keycore OS 1.0

A smartwatch UI/OS written in C on top of LVGL, targeting the PineTime (nRF52832, 64 KB RAM, 512 KB flash, 240x240 display).
License: MIT. No telemetry, no network code.

Apps: clock + alarm, stopwatch, torch, notes (QWERTY), calendar (events and birthdays), Bluetooth, themes, settings, KeyRUN, 5098, Blocks.
Launchers: Keycore Default (wheel) and Classic (tiles). Languages: EN, ES, FR, PT, RU, ID, DE (chosen in first-run setup).

## Status
| Item | State |
|---|---|
| UI and apps | Implemented; runs as a Linux desktop preview (SDL2 window) |
| Desktop Bluetooth (BlueZ) | Implemented: scan, brand-name decoding, pairing request, persistent reconnect |
| PineTime hardware layer (display, touch, button, charger, battery, RTC, flash, BLE) | NOT implemented |
| Size on the PineTime target | Flash 311 KB of 464 KB; static RAM 57 KB of 64 KB (44 KB LVGL pool) |
| Tested on a real PineTime | No |
| Flashable firmware | None is published, on purpose |

## Install the desktop preview (Linux x86_64, built on Lubuntu 26.04)
    curl -L -o keycore-os-1.0.run https://github.com/keycoreossmartwatch/keycore-os/releases/download/v1.0/keycore-os-1.0.run
    sh keycore-os-1.0.run
    keycore-os
The installer needs libsdl2 and BlueZ (it installs them on Debian/Ubuntu). The binary needs a glibc at least as new as the build machine's.

## Build from source
    ./setup.sh && make -j$(nproc) && ./kos
Requires build-essential, git, libsdl2-dev. Keys: Esc = watch button, F2 = charging animation preview, F2 = charging animation preview, F2 = charging animation preview, F2 = charging animation preview, F3 = lock, F4 = touch on/off, arrows/Space = games, mouse wheel = wheels.

## PineTime size check
    sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi
    ./check.sh
See docs/PORTING.md for the hardware porting contract.

## Privacy
No telemetry and no network code. The Bluetooth app renames the host adapter to "KeycoreWatch1.0" while it is open and restores the default name on exit.
