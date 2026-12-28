# Changelog

## Keycore 1.5 (ESP32-S3)
- New ESP-IDF 5.1.2 port for ESP32-S3 (`esp32s3/`) with board profiles
  (`generic_2_8`, `es3c28p`, `t_watch_s3`).
- Tested on ES3C28P (2.8" 240x320, ESP32-S3 N16R8): display, touch, Bluetooth LE,
  clock, storage.
- Touch without ghost presses; one bottom back arrow that always works.
- Bluetooth LE scan with device names (never raw MAC addresses), pairing prompt.
- Manual "Set time" (wizard and Settings), fine trim in ms/day, cold-start prompt
  after a power cut, optional external RTC (PCF8563 / DS3231).
- Storage screen with real chip data. No telemetry.
- Error/recovery screen for real faults (panic, watchdog, brownout, PSRAM, NVS).
- New apps: Calculator, Eco (memory), Ricochet (bricks), Tremor (minesweeper),
  Quad (connect four vs the watch). Touch controls in 5098 and Blocks.
- Power off from Settings (BOOT wakes the board).

## KeyCore OS 1.0 (PineTime / SDL simulator)
- First release: SDL simulator and compile check. No PineTime hardware layer in
  this repository.
