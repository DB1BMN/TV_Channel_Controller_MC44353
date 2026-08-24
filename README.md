# TV Channel Controller for MC44353 on ESP8266

Firmware for experimenting with historical analog-TV channel plans on an ESP8266-based controller. 

The current RF backend drives an **[ALPS MDLP3W104A UHF modulator with Motorola MC44353](https://github.com/DB1BMN/UHF_Modulator_ALPS_MDLP3W104A)** over I2C, while the software architecture is prepared for additional modulators and tuners.

The project focuses on three things:

- clean, editable channel plans that are independent of the attached RF device;
- deterministic RF/PLL programming and diagnostics;
- a human-friendly UI using two buttons, an SH1106 OLED and a serial terminal.

Current firmware: **[V5.2A](firmware/V5_2A)**.

## 🤖 AI Disclosure
This repository features code heavily generated using ChatGPT (OpenAI).

- **AI Contribution:** Architecture design, core logic, and debugging.
- **Human Contribution:** Prompt engineering, code review, integration, and testing.


## Main features

- ESP8266 / WeMos D1 mini, currently used on the [SH_ADM-1 board](https://github.com/DB1BMN/SH_ADM-1).
- 128x64 SH1106 OLED.
- Two buttons read through one ADC resistor ladder with startup calibration and runtime fault recovery.
- Two built-in historical channel plans:
  - CCIR B/G: 115 entries;
  - OIRT D/K: 100 entries.
- Rollover, auto-repeat and accelerated 10-entry button stepping.
- MC44353 PLL/register generation and real I2C programming.
- I2C ACK/NACK diagnostics without confusing ACK with PLL lock.
- Modular source layout (`Controller`, `ChannelPlans`, `RfSystems`, `MC44353Driver`, `ButtonInput`, `DisplayUi`, `TerminalParser`, ...).
- Serial command parser at 115200 baud.
- Channel-plan sanity checks with warnings for semantic oddities while keeping experimental entries usable.
- Integer frequencies in kHz; no floating-point channel data and no dynamic Arduino `String` objects in the parser/channel tables.

## Hardware currently used

```text
ESP8266 / WeMos D1 mini
  SDA: D2 / GPIO4
  SCL: D1 / GPIO5

SH1106 OLED
  I2C 7-bit:       0x3C
  I2C 8-bit WRITE: 0x78
  transaction clock: 400 kHz

ALPS MDLP3W104A / Motorola MC44353
  I2C 7-bit:       0x65
  I2C 8-bit WRITE: 0xCA
  transaction clock: 100 kHz
```

The MC44353 uses a 250 kHz RF raster. The firmware deliberately does not hide historical channels simply because the currently attached ALPS module is specified only for UHF operation.

## Serial terminal

Open the serial terminal at **115200 baud**. Commands are case-insensitive, so `HELP`, `help`, `Help` and `hELP` are equivalent.

Available in V5.2A:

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

### Useful examples

```text
HELP CHANNELS
STATUS
BUTTONS
I2C
PLANS
CHANNELS
CHANNELS 2
CHANNELS OIRT D/K
SYSTEMS
```

`PLANS`, `CHANNELS`, `STATUS`, `I2C`, `SYSTEMS`, `HELP` and `VERSION` are informational. In particular:

- `CHANNELS <plan>` **does not activate that plan** and does not retune the RF device;
- `STATUS` reports the state already held by the firmware and does not perform a fresh MC44353 transaction;
- `I2C` lists configured devices and addresses; it is not a bus scanner;
- `I2C=ACK` means only that the device acknowledged the bus transfer. It is not a PLL-lock indication.

`RESTART`/`REBOOT` and `BUTTONS CALIBRATE` are the only terminal commands in this release that intentionally change controller state.

## Channel plans

The important design rule is that a **channel plan describes the channel**, not the RF chip currently connected to the controller.

A normal entry is intentionally short:

```cpp
{ "E36", 591250, +5500, RfSystem::G, ChannelBand::UhfV },
```

The five visible fields are:

| Field | Meaning |
|---|---|
| `"E36"` | channel name / identifier |
| `591250` | Video Carrier in kHz |
| `+5500` | explicit Audio Carrier offset in kHz |
| `RfSystem::G` | RF system used to derive channel geometry |
| `ChannelBand::UhfV` | band label used by UI/diagnostics |

The explicit audio offset stays in the channel table on purpose: it is easy to read, easy to edit and directly measurable on a spectrum analyzer.

### Custom / user band labels

For laboratory or private entries you can replace the `ChannelBand` enum with a free text label:

```cpp
{ "TST", 591250, +5500, RfSystem::G, "Amateur" },
```

Internally this becomes a `ChannelBand::User` entry. The full custom label remains available to terminal diagnostics; the small OLED may clip long labels for display only.

Two entries may intentionally use the same Video Carrier frequency. The boot sanity check warns about the duplicate but leaves both entries selectable.

## RF systems and derived channel geometry

V5.2A currently defines four RF systems:

| System | Channel bandwidth | Video Carrier offset from lower channel edge | Expected audio offset |
|---|---:|---:|---:|
| B | 7.000 MHz | +1.250 MHz | +5.500 MHz |
| G | 8.000 MHz | +1.250 MHz | +5.500 MHz |
| D | 8.000 MHz | +1.250 MHz | +6.500 MHz |
| K | 8.000 MHz | +1.250 MHz | +6.500 MHz |

The `+1.250 MHz` value is the **Video Carrier position relative to the lower RF channel edge**. It is not the vestigial-sideband (VSB) bandwidth.

For E36 / System G the firmware derives:

```text
Video Carrier:      591.250 MHz
lower channel edge: 590.000 MHz
channel bandwidth:    8.000 MHz
channel center:     594.000 MHz
Audio Carrier:      596.750 MHz
```

The channel table therefore does not need to store redundant channel-center or bandwidth values.

## Editing an existing channel plan

Channel tables are in `ChannelPlans.cpp`.

1. Find the desired table, for example `CHANNELS_BG[]` or `CHANNELS_OIRT[]`.
2. Add, remove or edit entries while keeping the list ordered by Video Carrier frequency. Equal frequencies are allowed and produce a warning.
3. Use the correct `RfSystem` and explicit audio offset.
4. Keep channel names short enough for the current OLED field (the firmware validates this at boot).
5. Compile and inspect the boot-time `Channel Plan Sanity Check`.
6. Use `CHANNELS` in the terminal to print the complete result as a fixed-column table.

Example:

```cpp
constexpr ChannelEntry CHANNELS_BG[] = {
  ...
  { "E35", 583250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E36", 591250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "TST", 591250, +5500, RfSystem::G, "Amateur" },
  { "E37", 599250, +5500, RfSystem::G, ChannelBand::UhfV },
  ...
};
```

The duplicate E36/TST frequency is legal; it produces a warning and both entries remain separate positions in the list.

## Adding a new channel plan

A plan consists of a channel array plus a `ChannelPlan` descriptor:

```cpp
constexpr char CHANNEL_PLAN_USER_MENU_NAME[] = "USER";
constexpr char CHANNEL_PLAN_USER_TITLE[] = "My Channel List";
constexpr char CHANNEL_PLAN_USER_INITIAL_CHANNEL[] = "TST";

constexpr ChannelEntry CHANNELS_USER[] = {
  { "TST", 591250, +5500, RfSystem::G, "Amateur" },
};

constexpr uint16_t CHANNELS_USER_COUNT =
  static_cast<uint16_t>(sizeof(CHANNELS_USER) / sizeof(CHANNELS_USER[0]));

constexpr ChannelPlan CHANNEL_PLAN_USER = {
  CHANNEL_PLAN_USER_MENU_NAME,
  CHANNEL_PLAN_USER_TITLE,
  CHANNELS_USER,
  CHANNELS_USER_COUNT,
  CHANNEL_PLAN_USER_INITIAL_CHANNEL
};
```

Then add the descriptor to the registry in `ChannelPlans.cpp`:

```cpp
constexpr const ChannelPlan* CHANNEL_PLANS[] = {
  &CHANNEL_PLAN_BG,
  &CHANNEL_PLAN_OIRT,
  &CHANNEL_PLAN_USER
};
```

and update `CHANNEL_PLAN_COUNT` in `ChannelPlans.h` accordingly.

A future revision may derive that count automatically; V5.2A keeps the current explicit constant for regression stability.

If your new plan needs channel geometry other than the existing B/G/D/K definitions, add a new `RfSystem` value in `AppTypes.h` and its bandwidth / Video-Carrier-offset / expected-audio-offset definition in `RfSystems.cpp`. Do not duplicate channel-center values in every channel entry.

## Sanity-check philosophy

The firmware distinguishes broken data from unusual but intentional data.

**Fatal structural problems** include missing names, invalid enum values and channel geometry that cannot be derived.

**Warnings only** include:

- an explicit audio offset that differs from the usual value for the chosen `RfSystem`;
- duplicate Video Carrier frequencies under different channel names.

The firmware does not silently rewrite such entries. This makes historical research and laboratory experiments possible without making the channel table device-specific.

## Source layout

```text
TV_ChannelController_V5_2A.ino  Arduino entry point
Application.*                   startup/loop orchestration
Controller.*                    active plan/channel state
ChannelPlans.*                  editable channel data + validation
RfSystems.*                     B/G/D/K geometry + TuneRequest
MC44353Driver.*                 MC44353 PLL/register/I2C backend
ButtonInput.*                   ADC/button handling
DisplayUi.*                     SH1106 output
TerminalParser.*                serial command parser
Formatting.*                    shared fixed-column formatting
FirmwareConfig.h                hardware/timing/build configuration
AppTypes.h                      shared types
```

## Build

Tested with:

- Arduino ESP8266 core 3.1.2;
- board target `esp8266:esp8266:d1_mini`;
- Adafruit GFX Library;
- Adafruit SH110X;
- Adafruit BusIO (dependency of the Adafruit display stack).

Open the `TV_ChannelController_V5_2A` folder as an Arduino sketch and compile `TV_ChannelController_V5_2A.ino`.

## Current limitations / planned extensions

- Current active RF backend is the ALPS MDLP3W104A / MC44353.
- Active terminal commands such as `CHANNEL E36`, direct `FREQ`, Fine mode and raw LAB access are intentionally not part of V5.2A yet.
- Fine tuning will use the native raster of the selected RF device rather than one global step size.
- Additional drivers are planned for other available modulators/tuners.
- A known edge case remains: if the ESP8266 is removed and reinserted while the SH_ADM-1 and OLED stay powered, the OLED may require an explicit reinitialization path in a future release.

