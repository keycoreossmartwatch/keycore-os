# Contributing

- Hardware reports (works / does not work) are as valuable as code.
- New boards: add a profile in `esp32s3/boards/` and describe what you tested in `COMPATIBILITY.md`.
- Write drivers from datasheets. Do not copy GPL code into this MIT codebase.
- Check the licence of any third-party library before adding it (`THIRD_PARTY_LICENSES.md`).
- No telemetry, no network code. `./check.sh` must stay clean.
- Keep changes small, with the serial log or screenshot of what you tested.
