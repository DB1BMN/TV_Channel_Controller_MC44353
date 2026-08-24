#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "AppTypes.h"

class Controller;
class ButtonInput;

class DisplayUi {
public:
  DisplayUi();

  bool begin();
  bool available() const { return oledAvailable_; }

  void showBootScreen();
  void haltOnConfigurationError();
  void haltOnAdcCalibrationError(const AdcStats& stats);
  void showStartupCountdown(uint8_t seconds);
  void showCalibrationResult(const AdcStats& stats, uint8_t continueSeconds);
  void showOperatingScreen(const Controller& controller,
                           const ButtonInput& buttons,
                           ButtonState state);
  void showAdcRuntimeFault(uint16_t adcCode, const ButtonInput& buttons);
  void showChannelPlanMenu(uint8_t selectedPlanIndex);

private:
  void clearOled();
  void drawUnsignedRightAligned(uint32_t value, uint8_t y, uint8_t rightX);
  void drawOneDecimalRightAligned(float value, uint8_t y, uint8_t rightX);
  void drawAdcCodeLine(const char* label, uint8_t y, uint16_t value);
  void drawSigmaLine(uint8_t y, float variance);
  void drawCenteredInvertedHeading(const char* text);
  void drawCenteredText(const char* text, uint8_t y);
  void drawCenteredTextTriplet(const char* first,
                               const char* second,
                               const char* third,
                               uint8_t y);
  void drawCopyrightSymbol(uint8_t x, uint8_t y);
  void drawCenteredCopyrightLine(uint8_t y);
  void drawBootProgressBar(uint32_t elapsedMs);
  bool isDebugBuild() const;
  void printBootBanner() const;
  void printOledDisplayWarning() const;

  void showNormalOperatingScreen(const Controller& controller,
                                 const ButtonInput& buttons,
                                 ButtonState state);
  void showMC44353PLLDebugScreen(const Controller& controller,
                                 const ButtonInput& buttons,
                                 ButtonState state);
  void showMC44353I2CErrorScreen(const Controller& controller);

  Adafruit_SH1106G display_;
  bool oledAvailable_ = false;
};
