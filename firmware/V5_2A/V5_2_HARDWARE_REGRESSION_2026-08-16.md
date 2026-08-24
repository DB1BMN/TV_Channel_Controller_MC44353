# V5.2 Hardware Regression - 2026-08-16

Reference hardware: SH_ADM-1 with WeMos D1 mini / ESP8266, SH1106 OLED and ALPS MDLP3W104A / MC44353.

The complete V5.2 test plan was executed on real hardware. **Test steps 1 through 17 passed.**

Selected observations recorded during the test:

- ESP8266 Arduino core 3.1.2, board `d1_mini`.
- RAM global/static: 35948 / 80192 bytes (44%).
- IRAM: 60995 / 65536 bytes (93%).
- Flash/IROM: 284680 / 1048576 bytes (27%).
- Bootscreen `V5.2` / `DEBUG` OK.
- Channel-plan sanity checks and ADC calibration OK.
- E36 programmed correctly; measured RF approximately 591.222 MHz in the reported test.
- Parser is case-insensitive and whitespace-tolerant.
- Detailed HELP texts passed; optional `$` before a HELP target is accepted.
- `STATUS` is extensive but does not itself access the MC44353 I2C bus.
- `I2C` is informational only and does not generate bus activity.
- `BUTTONS CALIBRATE` works without reboot; implausible calibration with disconnected buttons is rejected; recovery after reconnection works.
- `PLANS` is view-only.
- `CHANNELS` can display a non-active plan without activating it or retuning RF.
- `SYSTEMS` and remaining test steps 10-17 passed.

V5.2A therefore uses V5.2 as its full functional regression baseline and only requires the differential checks in `TESTPLAN_V5_2A.md`.
