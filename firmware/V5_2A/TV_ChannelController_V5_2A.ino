// Board:     SH_ADM-1
// Purpose:   Modular TV channel control and MC44353 PLL / I2C controller
//
// Created:   DB1BMN
// Base:      V4.3 hardware-proven reference
// V5.0:      Architecture/refactoring release.  User-visible controller behavior,
//            MC44353 PLL/register logic, ADC calibration and channel data were
//            kept equivalent to V4.3 while responsibilities were split into modules.
// V5.0A:     Maintenance update: fixed column alignment on the MC44353 PLL debug screen.
// V5.1:      Introduces RfSystem-aware channel entries, derived channel geometry,
//            warning-only semantic checks and custom user-band labels while keeping
//            existing MC44353 RF programming behaviour unchanged.
// V5.2:      Adds a case-insensitive, line-oriented serial terminal with read-only
//            diagnostics, channel-plan/system listings, restart aliases and
//            on-demand button calibration.
// V5.2A:     Cosmetic maintenance update: fixed-column configuration output, ISO
//            build date in VERSION, clearer ADC threshold labels and explicit
//            last-I2C-status wording. RF/control behaviour is unchanged.
//
// Note:      Created with the help of ChatGPT 5.6 Sol

#include "Application.h"

Application application;

void setup()
{
  application.setup();
}

void loop()
{
  application.loop();
}
