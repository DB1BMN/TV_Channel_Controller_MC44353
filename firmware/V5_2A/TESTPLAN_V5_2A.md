# Differential Test Plan - TV Channel Controller V5.2A

## Scope

V5.2 passed the complete hardware test plan, including test steps 1 through 17. V5.2A is intentionally cosmetic, so only the changed output paths plus a short RF regression need to be retested.

## 1. Build and flash

1. Compile for `esp8266:esp8266:d1_mini` using the same toolchain as V5.2.
2. Flash the WeMos D1 mini.
3. Record RAM, IRAM and flash use for comparison.

**PASS:** no compiler/linker errors, upload and verification succeed.

## 2. Boot banner and configuration alignment

After boot, verify `V5.2A` and `DEBUG ACTIVE` on the OLED. In the terminal, all values in the startup/configuration blocks should begin in one vertical column, especially:

```text
Version/build:   V5.2A  YYYY-MM-DD
Copyright:       ...
AI assistant:    ...
Board:           SH_ADM-1
Channel plans:   2
Debug build:     YES
ADC debug:       OFF
PLL debug:       ON
MC44353 I2C:     ENABLED
Architecture:    modular RF-system model
```

and:

```text
*** MC44353 Configuration Check ***
I2C addr 7-bit:     0x65
I2C addr 8-bit W:   0xCA
I2C write:          ENABLED
Test mode:          4
VMD step:           3
AMD step:           3
V/S ratio step:     3
Result:             OK
```

**PASS:** no visibly drifting value column.

## 3. VERSION - ISO build date

Enter:

```text
VERSION
```

Verify:

```text
Version:           V5.2A
Build date:        YYYY-MM-DD
```

The build date must no longer be printed as `Aug 16 2026` or another `Mmm dd yyyy` form.

## 4. BUTTONS - threshold wording and ADC formats

Enter:

```text
BUTTONS
```

Verify:

- `Current` and `Reference` are shown in decimal and hex.
- A heading such as `ADC switching limits (state boundaries):` is printed.
- `NONE/DOWN`, `DOWN/UP` and `UP/BOTH` are clearly presented as switching limits, not nominal button ADC values.
- The numeric threshold values are plausible and navigation still works.

Optionally run:

```text
BUTTONS CALIBRATE
```

Verify the recalibration result uses the same state-boundary wording and the controller continues without reboot.

## 5. STATUS - cached I2C wording

Enter:

```text
STATUS
```

Verify the RF-device section contains:

```text
I2C 7-bit:          0x65
I2C 8-bit W:        0xCA
Last I2C status:    ACK
```

Observe SDA/SCL with the oscilloscope or logic analyzer if convenient.

**PASS:** `STATUS` itself causes no new MC44353 I2C transaction.

## 6. I2C information command

Enter:

```text
I2C
```

Verify OLED `0x3C / 0x78` and MC44353 `0x65 / 0xCA` are still printed correctly and the command remains informational only.

**PASS:** no scan and no extra modulator write is triggered.

## 7. Short RF/button regression

At E36 verify:

```text
N  = 2365 / 0x93D
C1 = 0xB6
C0 = 0x6C
FM = 0x24
FL = 0xF4
```

Then step once to E35 and once back to E36. Verify ACK and normal OLED/button operation. A full repeat/rollover/channel-plan regression is not required unless one of these checks fails, because V5.2 already passed the complete 17-step test.

## 8. Parser smoke test

Try a few spelling variants:

```text
help
HeLp VeRsIoN
buttons
STATUS
```

**PASS:** case-insensitive parsing remains unchanged.

## Acceptance

V5.2A can be frozen when tests 1-8 pass and there is no RF/I2C/button regression relative to V5.2.
