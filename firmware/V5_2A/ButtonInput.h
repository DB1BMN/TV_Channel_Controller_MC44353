#pragma once

#include <Arduino.h>
#include "AppTypes.h"

struct ButtonAction {
  bool occurred = false;
  ButtonState state = ButtonState::None;
  uint8_t stepSize = 0;
  bool repeated = false;
  uint32_t eventCount = 0;
};

class ButtonInput {
public:
  AdcStats measureStats(uint16_t sampleCount) const;
  uint16_t readAverage() const;
  float estimateInternalAdcVoltage(uint16_t adcCode) const;
  float estimateExternalA0Voltage(uint16_t adcCode) const;

  void configureFromOpenReference(uint16_t adcReference);
  uint16_t reference() const { return adcReference_; }
  uint16_t runtimeMinimum() const { return adcRuntimeMinimum_; }
  uint16_t thresholdNoneDown() const { return thresholdNoneDown_; }
  uint16_t thresholdDownUp() const { return thresholdDownUp_; }
  uint16_t thresholdUpBoth() const { return thresholdUpBoth_; }
  bool runtimeInputBlocked() const { return adcRuntimeInputBlocked_; }
  bool runtimeFaultReported() const { return adcRuntimeFaultReported_; }

  ButtonState classify(uint16_t adcCode) const;
  void updateDebouncedState(ButtonState rawState, uint32_t nowMs);
  ButtonState stableState() const { return stableState_; }

  ButtonAction processStableTransition(ButtonState newStableState, uint32_t nowMs);
  ButtonAction processAutoRepeat(uint32_t nowMs);
  bool channelPlanLongPressReached(uint32_t nowMs) const;

  bool processRuntimeProtection(uint16_t adcCode, uint32_t nowMs);
  bool consumeRuntimeFaultEvent(uint16_t& adcCode);
  bool consumeRuntimeRecoveryEvent(bool& wasReportedFault);

  void resetForNormalOperation(uint32_t nowMs);
  void setPostMenuHeldBoth(uint32_t nowMs);

  const __FlashStringHelper* buttonName(ButtonState state) const;

private:
  void resetAfterAdcRecovery(uint32_t nowMs);

  uint16_t adcReference_ = 0;
  uint16_t thresholdNoneDown_ = 0;
  uint16_t thresholdDownUp_ = 0;
  uint16_t thresholdUpBoth_ = 0;
  uint16_t adcRuntimeMinimum_ = 0;

  ButtonState candidateState_ = ButtonState::None;
  ButtonState stableState_ = ButtonState::None;
  uint32_t candidateSinceMs_ = 0;

  bool buttonArmed_ = true;
  uint32_t upPressCount_ = 0;
  uint32_t downPressCount_ = 0;
  uint32_t bothPressCount_ = 0;

  ButtonState heldButtonState_ = ButtonState::None;
  uint32_t buttonHoldStartMs_ = 0;
  uint32_t lastAutoRepeatMs_ = 0;

  bool adcRuntimeInputBlocked_ = false;
  bool adcRuntimeFaultReported_ = false;
  bool adcRuntimeFaultEvent_ = false;
  uint16_t adcRuntimeFaultCode_ = 0;
  bool adcRuntimeRecoveryEvent_ = false;
  bool adcRuntimeRecoveryWasReported_ = false;
  uint32_t adcRuntimeLowSinceMs_ = 0;
  uint32_t adcRuntimeRecoverySinceMs_ = 0;
};
