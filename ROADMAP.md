# Roadmap

Honest status. Items marked "idea" are not promised.

## Now
- T-Watch S3 port: bring-up tool is published, waiting for a tester's serial output (see docs/TWATCH-BRINGUP.md).
- Browser installer tested on more computers.

## Next (needs hardware or testers)
- Real T-Watch S3 support after tester data (panel init, offset, colour order, touch).
- PineTime: first test of the hardware layer on a real watch (currently compile-checked only).
- Move the ESP32 firmware from ES3C28P macros to the board layer (board.h).

## Ideas
- More languages and translation review.
- More games and apps.
- Battery RTC support on boards that have one (T-Watch S3 has a PCF8563).
- Vibration and motion sensor on boards that have them.

## Good first contributions
- Translation fixes.
- Photos of Keycore running on your board.
- A bring-up report for a board listed in COMPATIBILITY.md.
- Typos and documentation.

How to help: see CONTRIBUTING.md and PORTING.md.
