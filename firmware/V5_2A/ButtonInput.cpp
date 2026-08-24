#include "ButtonInput.h"
#include "FirmwareConfig.h"

AdcStats ButtonInput::measureStats(uint16_t sampleCount) const
{
  uint16_t minimum = ADC_MAX_CODE;
  uint16_t maximum = 0;
  float mean = 0.0f;
  float m2 = 0.0f;

  if (sampleCount == 0U) return {0, 0, 0, 0.0f};

  for (uint16_t i = 0; i < sampleCount; ++i) {
    const uint16_t value = static_cast<uint16_t>(analogRead(A0));
    if (value < minimum) minimum = value;
    if (value > maximum) maximum = value;

    const float delta = static_cast<float>(value) - mean;
    mean += delta / static_cast<float>(i + 1U);
    const float delta2 = static_cast<float>(value) - mean;
    m2 += delta * delta2;
    delay(CALIBRATION_SAMPLE_DELAY_MS);
  }

  AdcStats result;
  result.minimum = minimum;
  result.average = static_cast<uint16_t>(mean + 0.5f);
  result.maximum = maximum;
  result.variance = m2 / static_cast<float>(sampleCount);
  return result;
}

uint16_t ButtonInput::readAverage() const
{
  uint32_t sum = 0;
  for (uint8_t i = 0; i < RUNNING_SAMPLES; ++i) {
    sum += static_cast<uint16_t>(analogRead(A0));
    delay(RUNNING_SAMPLE_DELAY_MS);
  }
  return static_cast<uint16_t>((sum + RUNNING_SAMPLES / 2U) / RUNNING_SAMPLES);
}

float ButtonInput::estimateInternalAdcVoltage(uint16_t adcCode) const
{
  return static_cast<float>(adcCode) / static_cast<float>(ADC_MAX_CODE);
}

float ButtonInput::estimateExternalA0Voltage(uint16_t adcCode) const
{
  return estimateInternalAdcVoltage(adcCode) * WEMOS_A0_SCALE;
}

void ButtonInput::configureFromOpenReference(uint16_t adcReference)
{
  adcReference_ = adcReference;
  thresholdNoneDown_ = static_cast<uint16_t>(
    static_cast<uint32_t>(adcReference_) * THRESHOLD_NONE_DOWN_PERMILLE / 1000U
  );
  thresholdDownUp_ = static_cast<uint16_t>(
    static_cast<uint32_t>(adcReference_) * THRESHOLD_DOWN_UP_PERMILLE / 1000U
  );
  thresholdUpBoth_ = static_cast<uint16_t>(
    static_cast<uint32_t>(adcReference_) * THRESHOLD_UP_BOTH_PERMILLE / 1000U
  );
  adcRuntimeMinimum_ = static_cast<uint16_t>(
    static_cast<uint32_t>(adcReference_) * ADC_RUNTIME_MIN_PERMILLE / 1000U
  );
}

ButtonState ButtonInput::classify(uint16_t adcCode) const
{
  if (adcCode > thresholdNoneDown_) return ButtonState::None;
  if (adcCode > thresholdDownUp_) return ButtonState::Down;
  if (adcCode > thresholdUpBoth_) return ButtonState::Up;
  return ButtonState::Both;
}

void ButtonInput::updateDebouncedState(ButtonState rawState, uint32_t nowMs)
{
  if (rawState != candidateState_) {
    candidateState_ = rawState;
    candidateSinceMs_ = nowMs;
    return;
  }

  if ((candidateState_ != stableState_) &&
      (nowMs - candidateSinceMs_ >= DEBOUNCE_TIME_MS)) {
    stableState_ = candidateState_;
  }
}

ButtonAction ButtonInput::processStableTransition(ButtonState state, uint32_t nowMs)
{
  ButtonAction action;

  if (state == ButtonState::None) {
    buttonArmed_ = true;
    heldButtonState_ = ButtonState::None;
    return action;
  }

  if (!buttonArmed_) {
    if (state != heldButtonState_) heldButtonState_ = ButtonState::None;
    return action;
  }

  buttonArmed_ = false;
  action.occurred = true;
  action.state = state;
  action.stepSize = (state == ButtonState::Up || state == ButtonState::Down) ? 1 : 0;

  switch (state) {
    case ButtonState::Up:
      action.eventCount = ++upPressCount_;
      heldButtonState_ = ButtonState::Up;
      buttonHoldStartMs_ = nowMs;
      lastAutoRepeatMs_ = nowMs;
      break;

    case ButtonState::Down:
      action.eventCount = ++downPressCount_;
      heldButtonState_ = ButtonState::Down;
      buttonHoldStartMs_ = nowMs;
      lastAutoRepeatMs_ = nowMs;
      break;

    case ButtonState::Both:
      action.eventCount = ++bothPressCount_;
      heldButtonState_ = ButtonState::Both;
      buttonHoldStartMs_ = nowMs;
      break;

    case ButtonState::None:
      action.occurred = false;
      break;
  }

  return action;
}

ButtonAction ButtonInput::processAutoRepeat(uint32_t nowMs)
{
  ButtonAction action;

  if ((heldButtonState_ != ButtonState::Up) &&
      (heldButtonState_ != ButtonState::Down)) {
    return action;
  }

  if (stableState_ != heldButtonState_) {
    heldButtonState_ = ButtonState::None;
    return action;
  }

  const uint32_t holdTimeMs = nowMs - buttonHoldStartMs_;
  if (holdTimeMs < AUTO_REPEAT_START_MS) return action;

  uint8_t stepSize = 1;
  uint16_t repeatIntervalMs = AUTO_REPEAT_INTERVAL_MS;
  if (holdTimeMs >= FAST_REPEAT_START_MS) {
    stepSize = FAST_REPEAT_STEP;
    repeatIntervalMs = FAST_REPEAT_INTERVAL_MS;
  }

  if (nowMs - lastAutoRepeatMs_ < repeatIntervalMs) return action;
  lastAutoRepeatMs_ = nowMs;

  action.occurred = true;
  action.repeated = true;
  action.state = heldButtonState_;
  action.stepSize = stepSize;
  action.eventCount = (heldButtonState_ == ButtonState::Up) ? upPressCount_ : downPressCount_;
  return action;
}

bool ButtonInput::channelPlanLongPressReached(uint32_t nowMs) const
{
  return (heldButtonState_ == ButtonState::Both) &&
         (stableState_ == ButtonState::Both) &&
         (nowMs - buttonHoldStartMs_ >= CHANNEL_PLAN_MENU_HOLD_MS);
}

void ButtonInput::resetAfterAdcRecovery(uint32_t nowMs)
{
  candidateState_ = ButtonState::None;
  stableState_ = ButtonState::None;
  candidateSinceMs_ = nowMs;
  buttonArmed_ = true;
  heldButtonState_ = ButtonState::None;
}

bool ButtonInput::processRuntimeProtection(uint16_t adcCode, uint32_t nowMs)
{
  if (adcCode < adcRuntimeMinimum_) {
    adcRuntimeRecoverySinceMs_ = 0;

    if (!adcRuntimeInputBlocked_) {
      adcRuntimeInputBlocked_ = true;
      adcRuntimeLowSinceMs_ = nowMs;
      buttonArmed_ = false;
      heldButtonState_ = ButtonState::None;
    }

    if (!adcRuntimeFaultReported_ &&
        (nowMs - adcRuntimeLowSinceMs_ >= ADC_RUNTIME_FAULT_CONFIRM_MS)) {
      adcRuntimeFaultReported_ = true;
      adcRuntimeFaultEvent_ = true;
      adcRuntimeFaultCode_ = adcCode;
    }
    return false;
  }

  if (!adcRuntimeInputBlocked_) return true;

  const ButtonState recoveryState = classify(adcCode);
  if (recoveryState != ButtonState::None) {
    adcRuntimeRecoverySinceMs_ = 0;
    return false;
  }

  if (adcRuntimeRecoverySinceMs_ == 0U) {
    adcRuntimeRecoverySinceMs_ = nowMs;
    return false;
  }

  if (nowMs - adcRuntimeRecoverySinceMs_ < ADC_RUNTIME_RECOVERY_MS) return false;

  adcRuntimeRecoveryWasReported_ = adcRuntimeFaultReported_;
  adcRuntimeInputBlocked_ = false;
  adcRuntimeFaultReported_ = false;
  adcRuntimeLowSinceMs_ = 0;
  adcRuntimeRecoverySinceMs_ = 0;
  adcRuntimeRecoveryEvent_ = true;
  resetAfterAdcRecovery(nowMs);
  return true;
}

bool ButtonInput::consumeRuntimeFaultEvent(uint16_t& adcCode)
{
  if (!adcRuntimeFaultEvent_) return false;
  adcRuntimeFaultEvent_ = false;
  adcCode = adcRuntimeFaultCode_;
  return true;
}

bool ButtonInput::consumeRuntimeRecoveryEvent(bool& wasReportedFault)
{
  if (!adcRuntimeRecoveryEvent_) return false;
  adcRuntimeRecoveryEvent_ = false;
  wasReportedFault = adcRuntimeRecoveryWasReported_;
  adcRuntimeRecoveryWasReported_ = false;
  return true;
}

void ButtonInput::resetForNormalOperation(uint32_t nowMs)
{
  candidateState_ = ButtonState::None;
  stableState_ = ButtonState::None;
  candidateSinceMs_ = nowMs;
  buttonArmed_ = true;
  heldButtonState_ = ButtonState::None;

  adcRuntimeInputBlocked_ = false;
  adcRuntimeFaultReported_ = false;
  adcRuntimeFaultEvent_ = false;
  adcRuntimeRecoveryEvent_ = false;
  adcRuntimeLowSinceMs_ = 0;
  adcRuntimeRecoverySinceMs_ = 0;
}

void ButtonInput::setPostMenuHeldBoth(uint32_t nowMs)
{
  candidateState_ = ButtonState::Both;
  stableState_ = ButtonState::Both;
  candidateSinceMs_ = nowMs;
  buttonArmed_ = false;
  heldButtonState_ = ButtonState::None;
}

const __FlashStringHelper* ButtonInput::buttonName(ButtonState state) const
{
  switch (state) {
    case ButtonState::None: return F("NONE");
    case ButtonState::Up:   return F("UP");
    case ButtonState::Down: return F("DOWN");
    case ButtonState::Both: return F("BOTH");
  }
  return F("?");
}
