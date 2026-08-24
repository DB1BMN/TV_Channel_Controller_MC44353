#include "Application.h"
#include "FirmwareConfig.h"
#include "ChannelPlans.h"
#include "Formatting.h"
#include "RfSystems.h"
#include <Wire.h>

Application::Application()
  : controller_(device_),
    terminal_(Serial, controller_, buttons_, device_, ui_)
{
}

void Application::printChannelEvent(const char* eventName,
                                    uint32_t eventCount,
                                    uint8_t stepSize)
{
  const ChannelEntry& selectedChannel = controller_.currentChannel();

  printTextLeftAligned(Serial, eventName, 10);
  Serial.print(F("  count=")); printUnsignedRightAligned(Serial, eventCount, 6);
  Serial.print(F("  step=")); printUnsignedRightAligned(Serial, stepSize, 2);
  Serial.print(F("  channel=")); printTextLeftAligned(Serial, selectedChannel.Name, 5);
  Serial.print(F("  sys=")); Serial.print(rfSystemName(selectedChannel.System));
  Serial.print(F("  band=")); printChannelBandLeftAligned(Serial, selectedChannel, 7);
  Serial.print(F("  Video=")); printFrequencyMHzWithWholeWidth(Serial, selectedChannel.VideoCarrier_kHz, 3);
  Serial.print(F("  AudioOffset=")); printSignedFrequencyMHz(Serial, selectedChannel.AudioCarrierOffset_kHz);
  Serial.print(F("  Audio=")); printFrequencyMHzWithWholeWidth(Serial, controller_.currentAudioCarrier_kHz(), 3);

  TuneRequest request = {};
  if (controller_.currentTuneRequest(request)) {
    Serial.print(F("  Center=")); printFrequencyMHzWithWholeWidth(Serial, request.ChannelCenter_kHz, 3);
    Serial.print(F("  BW=")); Serial.print(request.ChannelBandwidth_kHz); Serial.print(F(" kHz"));
  }

  device_.printPLLCompact(Serial);
  Serial.println();
}

void Application::handleButtonAction(const ButtonAction& action)
{
  if (!action.occurred) return;

  if (action.state == ButtonState::Up) {
    controller_.changeChannel(NavigationDirection::Next, action.stepSize);
    printChannelEvent(action.repeated ? "AUTO UP" : "EVENT UP",
                      action.eventCount,
                      action.stepSize);
  }
  else if (action.state == ButtonState::Down) {
    controller_.changeChannel(NavigationDirection::Previous, action.stepSize);
    printChannelEvent(action.repeated ? "AUTO DOWN" : "EVENT DOWN",
                      action.eventCount,
                      action.stepSize);
  }
  else if (action.state == ButtonState::Both) {
    printChannelEvent("EVENT BOTH", action.eventCount, 0);
    Serial.println(F("Short BOTH action remains reserved for a later fine-tune mode."));
  }
}

bool Application::processRuntimeProtectionAndUi(uint16_t adcCode, uint32_t nowMs)
{
  const bool available = buttons_.processRuntimeProtection(adcCode, nowMs);

  uint16_t faultCode = 0;
  if (buttons_.consumeRuntimeFaultEvent(faultCode)) {
    lastButtonEventState_ = ButtonState::None;
    ui_.showAdcRuntimeFault(faultCode, buttons_);
  }

  return available;
}

void Application::consumeRecoveryAndRefresh()
{
  bool wasReportedFault = false;
  if (buttons_.consumeRuntimeRecoveryEvent(wasReportedFault)) {
    if (wasReportedFault) {
      Serial.println(F("[INFO]    ADC input recovered. Button input enabled."));
    }
    lastButtonEventState_ = ButtonState::None;
    ui_.showOperatingScreen(controller_, buttons_, ButtonState::None);
  }
}

bool Application::processMenuRuntimeProtection(uint16_t adcCode,
                                               uint32_t nowMs,
                                               uint8_t selectedPlanIndex)
{
  const bool available = processRuntimeProtectionAndUi(adcCode, nowMs);
  bool wasReportedFault = false;
  if (buttons_.consumeRuntimeRecoveryEvent(wasReportedFault)) {
    if (wasReportedFault) {
      Serial.println(F("[INFO]    ADC input recovered. Button input enabled."));
    }
    ui_.showChannelPlanMenu(selectedPlanIndex);
  }
  return available;
}

void Application::waitForButtonRelease(uint8_t selectedPlanIndex)
{
  uint32_t noneSinceMs = 0;
  while (true) {
    const uint16_t adcCode = buttons_.readAverage();
    const uint32_t nowMs = millis();

    if (!processMenuRuntimeProtection(adcCode, nowMs, selectedPlanIndex)) {
      noneSinceMs = 0;
      delay(1);
      continue;
    }

    const ButtonState state = buttons_.classify(adcCode);
    if (state == ButtonState::None) {
      if (noneSinceMs == 0U) noneSinceMs = nowMs;
      else if (nowMs - noneSinceMs >= DEBOUNCE_TIME_MS) return;
    }
    else noneSinceMs = 0;
    delay(1);
  }
}

ButtonState Application::waitForMenuButtonPress(uint8_t selectedPlanIndex)
{
  ButtonState menuCandidate = ButtonState::None;
  uint32_t candidateSinceMs = millis();

  while (true) {
    const uint16_t adcCode = buttons_.readAverage();
    const uint32_t nowMs = millis();

    if (!processMenuRuntimeProtection(adcCode, nowMs, selectedPlanIndex)) {
      menuCandidate = ButtonState::None;
      candidateSinceMs = nowMs;
      delay(1);
      continue;
    }

    const ButtonState rawState = buttons_.classify(adcCode);
    if (rawState != menuCandidate) {
      menuCandidate = rawState;
      candidateSinceMs = nowMs;
    }
    else if ((menuCandidate != ButtonState::None) &&
             (nowMs - candidateSinceMs >= DEBOUNCE_TIME_MS)) {
      return menuCandidate;
    }
    delay(1);
  }
}

bool Application::waitForMenuConfirmationHold(uint8_t selectedPlanIndex)
{
  const uint32_t holdStartMs = millis();
  while (true) {
    const uint16_t adcCode = buttons_.readAverage();
    const uint32_t nowMs = millis();

    if (!processMenuRuntimeProtection(adcCode, nowMs, selectedPlanIndex)) {
      delay(1);
      continue;
    }

    if (buttons_.classify(adcCode) != ButtonState::Both) return false;
    if (nowMs - holdStartMs >= CHANNEL_PLAN_CONFIRM_HOLD_MS) return true;
    delay(1);
  }
}

void Application::printChannelPlanSelectionOverview(uint8_t selectedPlanIndex)
{
  Serial.println();
  Serial.println(F("Available channel plans:"));

  for (uint8_t i = 0; i < CHANNEL_PLAN_COUNT; ++i) {
    Serial.print(F("  ")); Serial.print(i + 1U); Serial.print(F(": "));
    printTextLeftAligned(Serial, channelPlanAt(i).MenuName, OLED_CHANNEL_PLAN_MENU_WIDTH_CHARS);
    if (i == controller_.currentPlanIndex()) Serial.print(F("  [active]"));
    Serial.println();
  }

  Serial.println();
  Serial.print(F("Selection:     ")); Serial.println(channelPlanAt(selectedPlanIndex).MenuName);
  Serial.println();
  Serial.println(F("UP/DOWN selects, hold BOTH to confirm."));
}

void Application::printChannelPlanSelection(uint8_t selectedPlanIndex)
{
  Serial.print(F("Selection:     "));
  Serial.println(channelPlanAt(selectedPlanIndex).MenuName);
}

void Application::printConfirmedChannelPlan()
{
  const ChannelPlan& plan = controller_.currentPlan();
  const ChannelEntry& selectedChannel = controller_.currentChannel();
  const MC44353State& ds = device_.state();

  Serial.println();
  Serial.println(F("Channel plan confirmed:"));
  printPaddedLabel(Serial, "  Plan:", 18); Serial.println(plan.MenuName);
  printPaddedLabel(Serial, "  Channel:", 18); Serial.println(selectedChannel.Name);
  printPaddedLabel(Serial, "  RF System:", 18); Serial.println(rfSystemName(selectedChannel.System));
  printPaddedLabel(Serial, "  Band:", 18); printChannelBandName(Serial, selectedChannel); Serial.println();
  printPaddedLabel(Serial, "  VideoCarrier:", 18); printFrequencyMHz(Serial, selectedChannel.VideoCarrier_kHz); Serial.println();
  printPaddedLabel(Serial, "  AudioOffset:", 18); printSignedFrequencyMHz(Serial, selectedChannel.AudioCarrierOffset_kHz); Serial.println();
  printPaddedLabel(Serial, "  AudioCarrier:", 18); printFrequencyMHz(Serial, controller_.currentAudioCarrier_kHz()); Serial.println();

  TuneRequest request = {};
  if (controller_.currentTuneRequest(request)) {
    printPaddedLabel(Serial, "  ChannelCenter:", 18); printFrequencyMHz(Serial, request.ChannelCenter_kHz); Serial.println();
    printPaddedLabel(Serial, "  Bandwidth:", 18); printFrequencyMHz(Serial, request.ChannelBandwidth_kHz); Serial.println();
  }
  printPaddedLabel(Serial, "  PLL N:", 18);
  if (device_.isPLLDataValid(ds.PLL)) Serial.println(ds.PLL.DividerN);
  else Serial.println(F("INVALID"));

  if (ds.RegistersValid) {
    printPaddedLabel(Serial, "  C1:", 18); printHex2(Serial, ds.Registers.C1); Serial.println();
    printPaddedLabel(Serial, "  C0:", 18); printHex2(Serial, ds.Registers.C0); Serial.println();
    printPaddedLabel(Serial, "  FM:", 18); printHex2(Serial, ds.Registers.FM); Serial.println();
    printPaddedLabel(Serial, "  FL:", 18); printHex2(Serial, ds.Registers.FL); Serial.println();
  }

  printPaddedLabel(Serial, "  I2C:", 18); device_.printI2CStatusCompact(Serial);
  if (ds.I2CStatus == MC44353I2CStatus::Error) {
    Serial.print(F(" (")); Serial.print(device_.wireResultText(ds.WireResult)); Serial.print(')');
  }
  Serial.println();
}

void Application::runChannelPlanSelectionMenu()
{
  uint8_t selectedPlanIndex = controller_.currentPlanIndex();

  Serial.println();
  Serial.println(F("*** Channel Plan Selection ***"));
  printChannelPlanSelectionOverview(selectedPlanIndex);
  ui_.showChannelPlanMenu(selectedPlanIndex);
  waitForButtonRelease(selectedPlanIndex);

  while (true) {
    const ButtonState menuButton = waitForMenuButtonPress(selectedPlanIndex);

    if (menuButton == ButtonState::Up) {
      ++selectedPlanIndex;
      if (selectedPlanIndex >= CHANNEL_PLAN_COUNT) selectedPlanIndex = 0;
      ui_.showChannelPlanMenu(selectedPlanIndex);
      printChannelPlanSelection(selectedPlanIndex);
      waitForButtonRelease(selectedPlanIndex);
    }
    else if (menuButton == ButtonState::Down) {
      selectedPlanIndex = (selectedPlanIndex == 0U)
        ? CHANNEL_PLAN_COUNT - 1U
        : selectedPlanIndex - 1U;
      ui_.showChannelPlanMenu(selectedPlanIndex);
      printChannelPlanSelection(selectedPlanIndex);
      waitForButtonRelease(selectedPlanIndex);
    }
    else if (menuButton == ButtonState::Both) {
      if (!waitForMenuConfirmationHold(selectedPlanIndex)) {
        Serial.print(F("Not confirmed: hold BOTH for "));
        Serial.print(static_cast<float>(CHANNEL_PLAN_CONFIRM_HOLD_MS) / 1000.0f, 1);
        Serial.println(F(" s."));
        waitForButtonRelease(selectedPlanIndex);
        continue;
      }

      controller_.selectPlan(selectedPlanIndex);
      printConfirmedChannelPlan();
      break;
    }
  }

  buttons_.setPostMenuHeldBoth(millis());
  lastButtonEventState_ = ButtonState::None;
  ui_.showOperatingScreen(controller_, buttons_, ButtonState::Both);
}

void Application::printCalibrationResult(const AdcStats& stats)
{
  const ChannelEntry& selectedChannel = controller_.currentChannel();

  Serial.println();
  Serial.println(F("--- Calibration Done ---"));
  Serial.println(F("The open-button state is the maximum level."));
  Serial.println(F("The average value is used as the ADC reference,"));
  Serial.println(F("not a single noise peak."));

  constexpr uint8_t calibrationLabelWidth = 19;
  printPaddedLabel(Serial, "Minimum:", calibrationLabelWidth); printAdcCodeAligned(Serial, stats.minimum); Serial.println();
  printPaddedLabel(Serial, "Reference:", calibrationLabelWidth); printAdcCodeAligned(Serial, buttons_.reference()); Serial.println();
  printPaddedLabel(Serial, "Maximum:", calibrationLabelWidth); printAdcCodeAligned(Serial, stats.maximum); Serial.println();
  printPaddedLabel(Serial, "Variance sigma^2:", calibrationLabelWidth); printOneDecimalRightAligned(Serial, stats.variance, 4); Serial.println(F(" Counts^2"));

  Serial.println();
  Serial.println(F("Calculated switching thresholds (state boundaries):"));
  Serial.print(F("NONE/DOWN:     ")); printAdcCodeAligned(Serial, buttons_.thresholdNoneDown()); Serial.println();
  Serial.print(F("DOWN/UP:       ")); printAdcCodeAligned(Serial, buttons_.thresholdDownUp()); Serial.println();
  Serial.print(F("UP/BOTH:       ")); printAdcCodeAligned(Serial, buttons_.thresholdUpBoth()); Serial.println();
  Serial.print(F("Runtime floor: ")); printAdcCodeAligned(Serial, buttons_.runtimeMinimum()); Serial.println(F("  (15.0 % of reference)"));

  const ChannelPlan& plan = controller_.currentPlan();
  Serial.println();
  Serial.print(F("Channel plan:    ")); Serial.println(plan.Title);
  Serial.print(F("Channel entries: ")); Serial.println(plan.ChannelCount);
  Serial.print(F("Start channel:   ")); Serial.print(selectedChannel.Name); Serial.print(F("  system ")); Serial.print(rfSystemName(selectedChannel.System)); Serial.print(F("  ")); printChannelBandName(Serial, selectedChannel); Serial.println();
  Serial.print(F("VideoCarrier:    ")); printFrequencyMHz(Serial, selectedChannel.VideoCarrier_kHz); Serial.println();
  Serial.print(F("AudioOffset:     ")); printSignedFrequencyMHz(Serial, selectedChannel.AudioCarrierOffset_kHz); Serial.println();
  Serial.print(F("AudioCarrier:    ")); printFrequencyMHz(Serial, controller_.currentAudioCarrier_kHz()); Serial.println();

  TuneRequest request = {};
  if (controller_.currentTuneRequest(request)) {
    Serial.print(F("ChannelCenter:   ")); printFrequencyMHz(Serial, request.ChannelCenter_kHz); Serial.println();
    Serial.print(F("Bandwidth:       ")); printFrequencyMHz(Serial, request.ChannelBandwidth_kHz); Serial.println();
  }

  device_.printCalculationDetails(Serial, selectedChannel);

  Serial.println();
  Serial.print(F("ADC debug stream:   "));
  if (DEBUG_ADC) {
    Serial.print(F("ON, interval ")); Serial.print(ADC_DEBUG_INTERVAL_MS); Serial.println(F(" ms"));
  }
  else Serial.println(F("OFF"));

  Serial.print(F("PLL OLED debug:      ")); Serial.println(DEBUG_PLL ? F("ON") : F("OFF"));
  Serial.print(F("MC44353 I2C state:   ")); device_.printI2CStatusCompact(Serial);
  const MC44353State& ds = device_.state();
  if (ds.I2CStatus == MC44353I2CStatus::Error) {
    Serial.print(F(" (")); Serial.print(device_.wireResultText(ds.WireResult)); Serial.print(')');
  }
  Serial.println();
  Serial.print(F("ADC fault confirm:   ")); Serial.print(ADC_RUNTIME_FAULT_CONFIRM_MS); Serial.println(F(" ms"));
  Serial.print(F("ADC recovery time:   ")); Serial.print(ADC_RUNTIME_RECOVERY_MS); Serial.println(F(" ms released"));
}

void Application::printTerminalCalibrationResult(const AdcStats& stats)
{
  Serial.println();
  Serial.println(F("Button calibration complete"));
  Serial.println(F("---------------------------"));
  printPaddedLabel(Serial, "Minimum:", 20); printAdcCodeAligned(Serial, stats.minimum); Serial.println();
  printPaddedLabel(Serial, "Reference:", 20); printAdcCodeAligned(Serial, buttons_.reference()); Serial.println();
  printPaddedLabel(Serial, "Maximum:", 20); printAdcCodeAligned(Serial, stats.maximum); Serial.println();
  printPaddedLabel(Serial, "Variance sigma^2:", 20); printOneDecimalRightAligned(Serial, stats.variance, 5); Serial.println(F(" Counts^2"));
  Serial.println();
  Serial.println(F("ADC switching limits (state boundaries):"));
  printPaddedLabel(Serial, "NONE/DOWN:", 20); printAdcCodeAligned(Serial, buttons_.thresholdNoneDown()); Serial.println();
  printPaddedLabel(Serial, "DOWN/UP:", 20); printAdcCodeAligned(Serial, buttons_.thresholdDownUp()); Serial.println();
  printPaddedLabel(Serial, "UP/BOTH:", 20); printAdcCodeAligned(Serial, buttons_.thresholdUpBoth()); Serial.println();
  printPaddedLabel(Serial, "Runtime floor:", 20); printAdcCodeAligned(Serial, buttons_.runtimeMinimum()); Serial.println();
  Serial.println(F("New calibration is active; no controller restart was performed."));
}

void Application::runTerminalButtonCalibration()
{
  Serial.println();
  Serial.println(F("*** Button ADC Recalibration ***"));
  Serial.println(F("Release both buttons. Measurement starts in 2 seconds."));
  Serial.println(F("The existing calibration is kept unless the new measurement is plausible."));

  for (int8_t seconds = 2; seconds > 0; --seconds) {
    Serial.print(F("  "));
    Serial.println(seconds);
    delay(1000);
  }

  analogRead(A0);
  delay(10);
  const AdcStats calibration = buttons_.measureStats(CALIBRATION_SAMPLES);

  if (calibration.minimum < ADC_OPEN_MIN_PLAUSIBLE_CODE) {
    Serial.println();
    Serial.println(F("ERROR: Button calibration rejected."));
    Serial.println(F("The ADC input is below the plausible open-button range."));
    printPaddedLabel(Serial, "Measured minimum:", 20); printAdcCodeAligned(Serial, calibration.minimum); Serial.println();
    printPaddedLabel(Serial, "Measured average:", 20); printAdcCodeAligned(Serial, calibration.average); Serial.println();
    printPaddedLabel(Serial, "Required minimum:", 20); printAdcCodeAligned(Serial, ADC_OPEN_MIN_PLAUSIBLE_CODE); Serial.println();
    printPaddedLabel(Serial, "Old reference:", 20); printAdcCodeAligned(Serial, buttons_.reference()); Serial.println();
    Serial.println(F("Old calibration remains active."));
    return;
  }

  buttons_.configureFromOpenReference(calibration.average);
  const uint32_t nowMs = millis();
  buttons_.resetForNormalOperation(nowMs);
  lastButtonEventState_ = ButtonState::None;
  lastButtonEventMs_ = nowMs;
  lastAdcDebugMs_ = nowMs;

  printTerminalCalibrationResult(calibration);
  ui_.showOperatingScreen(controller_, buttons_, ButtonState::None);
}

bool Application::processTerminal()
{
  const TerminalAction action = terminal_.poll();

  if (action == TerminalAction::Restart) {
    Serial.flush();
    delay(50);
    ESP.restart();
    return true;
  }

  if (action == TerminalAction::CalibrateButtons) {
    runTerminalButtonCalibration();
    return true;
  }

  return false;
}

void Application::printAdcDebugValues(uint16_t adcCode,
                                      ButtonState state,
                                      bool buttonInputAvailable)
{
  const float relativePercent = 100.0f * static_cast<float>(adcCode) /
                                static_cast<float>(buttons_.reference());
  Serial.print(F("ADC=")); printAdcCodeAligned(Serial, adcCode);
  Serial.print(F("  Rel=")); Serial.print(relativePercent, 1); Serial.print(F(" %"));
  Serial.print(F("  Vadc~=")); Serial.print(buttons_.estimateInternalAdcVoltage(adcCode), 3); Serial.print(F(" V"));
  Serial.print(F("  A0~=")); Serial.print(buttons_.estimateExternalA0Voltage(adcCode), 3); Serial.print(F(" V"));
  Serial.print(F("  Button="));
  Serial.print(buttonInputAvailable ? buttons_.buttonName(state) : F("BLOCKED"));
  Serial.println();
}

void Application::setup()
{
  Serial.begin(TERMINAL_BAUD);
  delay(500);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(MC44353_I2C_CLOCK_Hz);
  ui_.begin();
  ui_.showBootScreen();

  bool allChannelPlansValid = true;
  const bool deviceConfigurationValid = device_.validateConfiguration();

  for (uint8_t i = 0; i < CHANNEL_PLAN_COUNT; ++i) {
    const ChannelPlan& plan = channelPlanAt(i);
    if (!validateChannelPlan(plan)) allChannelPlansValid = false;

    // Device capability remains deliberately informational in V5.2A.  A complete
    // historical/user channel plan must not become a fatal configuration error
    // merely because the currently attached RF device cannot represent every
    // entry.  The selected channel is checked again when it is programmed.
    device_.validateCompatibility(plan);
  }

  if (!deviceConfigurationValid || !allChannelPlansValid) {
    ui_.haltOnConfigurationError();
  }

  controller_.initializeChannelPositions();
  ui_.showStartupCountdown(START_COUNTDOWN_S);

  analogRead(A0);
  delay(10);
  const AdcStats calibration = buttons_.measureStats(CALIBRATION_SAMPLES);
  if (calibration.minimum < ADC_OPEN_MIN_PLAUSIBLE_CODE) {
    ui_.haltOnAdcCalibrationError(calibration);
  }

  buttons_.configureFromOpenReference(calibration.average);

  // Same hardware activation point as V4.3: only after configuration and ADC
  // startup validation have passed is the real MC44353 addressed.
  controller_.applyCurrentChannel();

  printCalibrationResult(calibration);
  ui_.showCalibrationResult(calibration, CALIBRATION_CONTINUE_COUNTDOWN_S);

  const uint32_t readyMs = millis();
  buttons_.resetForNormalOperation(readyMs);
  lastButtonEventState_ = ButtonState::None;
  lastButtonEventMs_ = readyMs;
  lastAdcDebugMs_ = readyMs;

  ui_.showOperatingScreen(controller_, buttons_, buttons_.stableState());
  Serial.println();
  Serial.println(F("Ready for button input."));
  terminal_.begin();
}

void Application::loop()
{
  if (processTerminal()) return;

  const uint16_t adcCode = buttons_.readAverage();
  const uint32_t nowMs = millis();

  const bool buttonInputAvailable = processRuntimeProtectionAndUi(adcCode, nowMs);
  if (!buttonInputAvailable) {
    lastButtonEventState_ = ButtonState::None;
    if (DEBUG_ADC && (nowMs - lastAdcDebugMs_ >= ADC_DEBUG_INTERVAL_MS)) {
      lastAdcDebugMs_ = nowMs;
      printAdcDebugValues(adcCode, ButtonState::None, false);
    }
    delay(1);
    return;
  }

  consumeRecoveryAndRefresh();

  const ButtonState rawState = buttons_.classify(adcCode);
  const ButtonState previousStableState = buttons_.stableState();
  buttons_.updateDebouncedState(rawState, nowMs);
  const ButtonState stableState = buttons_.stableState();

  bool buttonEvent = false;

  if (stableState != previousStableState) {
    const ButtonAction action = buttons_.processStableTransition(stableState, nowMs);
    if (action.occurred) {
      handleButtonAction(action);
      buttonEvent = true;
    }
  }

  const ButtonAction repeatAction = buttons_.processAutoRepeat(nowMs);
  if (repeatAction.occurred) {
    handleButtonAction(repeatAction);
    buttonEvent = true;
  }

  if (buttons_.channelPlanLongPressReached(nowMs)) {
    runChannelPlanSelectionMenu();
    lastAdcDebugMs_ = millis();
    return;
  }

  if (buttonEvent) {
    lastButtonEventState_ = stableState;
    lastButtonEventMs_ = nowMs;
    ui_.showOperatingScreen(controller_, buttons_, lastButtonEventState_);
  }

  const bool buttonEventActive = (lastButtonEventState_ != ButtonState::None);
  if (buttonEventActive && (nowMs - lastButtonEventMs_ >= BUTTON_EVENT_HOLD_MS)) {
    const ButtonState displayedEventState = lastButtonEventState_;
    lastButtonEventState_ = ButtonState::None;
    if (stableState != displayedEventState) {
      ui_.showOperatingScreen(controller_, buttons_, stableState);
    }
  }
  else if (!buttonEventActive &&
           (stableState != previousStableState) &&
           !buttonEvent) {
    ui_.showOperatingScreen(controller_, buttons_, stableState);
  }

  if (DEBUG_ADC && (nowMs - lastAdcDebugMs_ >= ADC_DEBUG_INTERVAL_MS)) {
    lastAdcDebugMs_ = nowMs;
    printAdcDebugValues(adcCode, stableState, true);
  }
}
