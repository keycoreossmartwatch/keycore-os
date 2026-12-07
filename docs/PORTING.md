# Porting Keycore OS to the PineTime

All hardware access goes through `hal.h`. The desktop build implements it in `src/hal_sdl.c`;
`pinetime/stub.c` is only a size-measurement stub (it draws nothing and stores nothing).

A real port must implement, on the nRF52832:
- `hal_localtime`, `hal_save`/`hal_load` (persistent settings in flash), `hal_beep`
- `hal_set_brightness`, `hal_battery`, `hal_charging`, `hal_sysinfo`
- a display flush callback for the 240x240 ST7789 (partial buffer, 8 lines today) and the touch controller
- `hal_ble_*` (planned on NimBLE: advertise as KeycoreWatch1.0; Battery, Device Information, Current Time, Alert Notification services)

Memory budget (measured): flash about 310 KB of 464 KB; static RAM about 57 KB of 64 KB, of which 44 KB is the LVGL pool.
That leaves little room for a BLE stack, so the UI must be slimmed before one is added.

Boot layout: `pinetime/pinetime.ld` links at 0x0 with no bootloader. PineTime community firmwares normally run
behind the MCUboot bootloader with the application at 0x8000. Do not flash this to a watch without SWD access to recover it.
Do not copy code from GPL projects such as InfiniTime into this MIT-licensed codebase; write drivers from the datasheets.
