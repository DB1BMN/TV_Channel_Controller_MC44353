# TV Channel Controller V5.2A

V5.2A is a small cosmetic maintenance release based on the hardware-tested V5.2 terminal-parser build. It deliberately does **not** change channel data, button timing, RF calculations, MC44353 register generation or normal I2C behaviour.

## Changes from V5.2

- Boot/configuration output now uses fixed label widths so value columns stay vertically aligned.
- `MC44353 Configuration Check` uses the same fixed-column formatting, including the result line.
- `Architecture:` is version-neutral (`modular RF-system model`) instead of referring to V5.1.
- `VERSION` converts the compiler macro `__DATE__` to ISO format (`YYYY-MM-DD`).
- `BUTTONS` explicitly labels `NONE/DOWN`, `DOWN/UP` and `UP/BOTH` as ADC switching limits / state boundaries.
- Button-calibration output uses the same wording for calculated thresholds.
- `STATUS` says `Last I2C status:` to make clear that it reports cached state and performs no new modulator transaction.
- The local ASCII-only `asciiUpper()` helper now contains a source-code comment explaining why the parser does not call the C/C++ `toupper()` function directly.
- The `__DATE__` to ISO conversion was moved to the shared `Formatting` module so OLED and terminal use one implementation.

## Why a local `asciiUpper()`?

The command grammar is intentionally ASCII-only. The tiny helper:

- is deterministic and locale-independent on the embedded target,
- avoids the signed-`char` caveat of the C/C++ `toupper()` API,
- performs no allocation,
- only affects command/name comparisons; user free text is not rewritten.

## Terminal command set

Unchanged from V5.2:

```text
HELP
HELP <command>
?

VERSION
STATUS

RESTART
REBOOT

BUTTONS
BUTTONS CALIBRATE

I2C

PLANS
CHANNELS
CHANNELS <plan>

SYSTEMS
```

Commands and plan selectors are case-insensitive. `PLANS`, `CHANNELS`, `STATUS`, `I2C`, `SYSTEMS`, `HELP` and `VERSION` are informational. `CHANNELS <plan>` never activates the viewed plan and never retunes the RF device.

## Important diagnostics

I2C addresses are shown in both forms used during this project:

```text
OLED SH1106
  7-bit:       0x3C
  8-bit WRITE: 0x78

MC44353
  7-bit:       0x65
  8-bit WRITE: 0xCA
```

ADC codes are printed in decimal and hexadecimal. `I2C=ACK` is a bus acknowledgement only and must not be interpreted as PLL lock.

## Regression baseline

The complete V5.2 hardware test plan, steps 1 through 17, passed on the SH_ADM-1 / WeMos D1 mini / ALPS MDLP3W104A setup before V5.2A was prepared. Therefore `TESTPLAN_V5_2A.md` intentionally concentrates on the cosmetic differences plus a short RF regression.

Known E36 reference remains:

```text
Video Carrier: 591.250 MHz
PLL N:          2365 / 0x93D
C1:             0xB6
C0:             0x6C
FM:             0x24
FL:             0xF4
I2C write byte: 0xCA
```

## Host-side verification

The V5.2A source modules and Arduino entry file were compiled and linked against lightweight Arduino/Wire/SH1106 host stubs with C++17, `-Wall -Wextra -Werror`. The resulting host executable also ran successfully. This is a syntax/link regression check only; the actual ESP8266 Arduino build and hardware test remain authoritative.
