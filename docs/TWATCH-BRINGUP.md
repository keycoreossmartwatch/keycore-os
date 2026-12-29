# T-Watch S3 bring-up (testers wanted)

Status: **port in progress, untested.** This small tool does not run the full Keycore OS.
It checks what a real T-Watch S3 answers, so the hardware layer can be written from facts.

Pins: LilyGoLib `variants/lilygo_twatch_s3/pins_arduino.h` (MIT). AXP2101 registers: XPowersLib (MIT).

## Flash
    python3 -m esptool --chip esp32s3 write_flash 0x0 bringup-twatch-s3.bin

(File: `docs/firmware/bringup-twatch-s3.bin`. If the watch is not detected, enter download mode as described in LilyGo's documentation.)

## Read the output
    python3 -m serial.tools.miniterm /dev/ttyACM0 115200

## Please report
1. The serial lines (about 15), starting at `=== Keycore T-Watch S3 bring-up`.
2. Does the backlight turn on? Does the screen show red, green, blue, white in that order? Any wrong colours, shifted image or inverted colours?
3. Do `touch n=.. x=.. y=..` lines appear when you touch the screen?

Open an issue at https://github.com/keycoreossmartwatch/keycore-os/issues with that text.
The tool only writes AXP2101 registers if the chip ID is 0x4A. It does not touch DCDC rails.
