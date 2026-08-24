#pragma once

#include <Arduino.h>
#include "MC44353Driver.h"
#include "Controller.h"
#include "ButtonInput.h"
#include "DisplayUi.h"
#include "TerminalParser.h"

class Application {
public:
  Application();
  void setup();
  void loop();

  // Central high-level controller path shared by physical UI and terminal.
  // Future active terminal commands must not bypass Controller state handling.
  Controller& controller() { return controller_; }

private:
  void handleButtonAction(const ButtonAction& action);
  void printChannelEvent(const char* eventName,
                         uint32_t eventCount,
                         uint8_t stepSize);
  void printCalibrationResult(const AdcStats& stats);
  void printTerminalCalibrationResult(const AdcStats& stats);
  void runTerminalButtonCalibration();
  bool processTerminal();
  void printAdcDebugValues(uint16_t adcCode,
                           ButtonState state,
                           bool buttonInputAvailable);

  bool processRuntimeProtectionAndUi(uint16_t adcCode, uint32_t nowMs);
  void consumeRecoveryAndRefresh();

  void runChannelPlanSelectionMenu();
  void waitForButtonRelease(uint8_t selectedPlanIndex);
  ButtonState waitForMenuButtonPress(uint8_t selectedPlanIndex);
  bool waitForMenuConfirmationHold(uint8_t selectedPlanIndex);
  bool processMenuRuntimeProtection(uint16_t adcCode,
                                    uint32_t nowMs,
                                    uint8_t selectedPlanIndex);
  void printChannelPlanSelectionOverview(uint8_t selectedPlanIndex);
  void printChannelPlanSelection(uint8_t selectedPlanIndex);
  void printConfirmedChannelPlan();

  MC44353Driver device_;
  Controller controller_;
  ButtonInput buttons_;
  DisplayUi ui_;
  TerminalParser terminal_;

  ButtonState lastButtonEventState_ = ButtonState::None;
  uint32_t lastButtonEventMs_ = 0;
  uint32_t lastAdcDebugMs_ = 0;
};
