#include "DisplayUi.h"
#include "FirmwareConfig.h"
#include "Formatting.h"
#include "ChannelPlans.h"
#include "Controller.h"
#include "ButtonInput.h"
#include "MC44353Driver.h"
#include <Wire.h>
#include <cstring>

constexpr uint8_t OLED_ADC_DECIMAL_RIGHT_X = 72;
constexpr uint8_t OLED_ADC_SUFFIX_X        = 78;

DisplayUi::DisplayUi()
  : display_(OLED_WIDTH,
             OLED_HEIGHT,
             &Wire,
             OLED_RESET,
             OLED_I2C_CLOCK_Hz,
             MC44353_I2C_CLOCK_Hz)
{
}

bool DisplayUi::begin()
{
  oledAvailable_ = display_.begin(OLED_ADDRESS, true);
  if (oledAvailable_) {
    display_.clearDisplay();
    display_.display();
  }
  return oledAvailable_;
}

void DisplayUi::clearOled()
{
  if (!oledAvailable_) return;
  display_.clearDisplay();
  display_.setTextSize(1);
  display_.setTextColor(SH110X_WHITE);
  display_.setCursor(0, 0);
}

void DisplayUi::drawUnsignedRightAligned(uint32_t value, uint8_t y, uint8_t rightX)
{
  const uint8_t digits = decimalDigitCount(value);
  const uint16_t widthPixels = static_cast<uint16_t>(digits) * 6U;
  uint8_t x = (widthPixels < rightX) ? static_cast<uint8_t>(rightX - widthPixels) : 0;
  display_.setCursor(x, y);
  display_.print(value);
}

void DisplayUi::drawOneDecimalRightAligned(float value, uint8_t y, uint8_t rightX)
{
  if (value < 0.0f) value = 0.0f;
  const uint32_t scaled = static_cast<uint32_t>(value * 10.0f + 0.5f);
  const uint32_t whole = scaled / 10UL;
  const uint8_t fractional = static_cast<uint8_t>(scaled % 10UL);
  const uint8_t characters = decimalDigitCount(whole) + 2U;
  const uint16_t widthPixels = static_cast<uint16_t>(characters) * 6U;
  uint8_t x = (widthPixels < rightX) ? static_cast<uint8_t>(rightX - widthPixels) : 0;

  display_.setCursor(x, y);
  display_.print(whole);
  display_.print('.');
  display_.print(fractional);
}

void DisplayUi::drawAdcCodeLine(const char* label, uint8_t y, uint16_t value)
{
  display_.setCursor(0, y);
  display_.print(label);
  drawUnsignedRightAligned(value, y, OLED_ADC_DECIMAL_RIGHT_X);
  display_.setCursor(OLED_ADC_SUFFIX_X, y);
  display_.print('(');
  printHex3(display_, value);
  display_.print(')');
}

void DisplayUi::drawSigmaLine(uint8_t y, float variance)
{
  display_.setCursor(0, y);
  display_.print(F("Sigma^2:"));
  drawOneDecimalRightAligned(variance, y, OLED_ADC_DECIMAL_RIGHT_X);
  display_.setCursor(OLED_ADC_SUFFIX_X, y);
  display_.print(F("Counts^2"));
}

void DisplayUi::drawCenteredInvertedHeading(const char* text)
{
  const uint16_t textWidth = static_cast<uint16_t>(strlen(text)) * 6U;
  uint8_t textX = (textWidth < OLED_WIDTH)
    ? static_cast<uint8_t>((OLED_WIDTH - textWidth) / 2U) : 0;
  display_.fillRect(0, 0, OLED_WIDTH, OLED_HEADING_BAR_HEIGHT, SH110X_WHITE);
  display_.setTextColor(SH110X_BLACK);
  display_.setCursor(textX, OLED_HEADING_TEXT_Y);
  display_.print(text);
  display_.setTextColor(SH110X_WHITE);
}

void DisplayUi::drawCenteredText(const char* text, uint8_t y)
{
  if (text == nullptr) return;
  const uint16_t textWidth = static_cast<uint16_t>(strlen(text)) * 6U;
  uint8_t textX = (textWidth < OLED_WIDTH)
    ? static_cast<uint8_t>((OLED_WIDTH - textWidth) / 2U) : 0;
  display_.setTextColor(SH110X_WHITE);
  display_.setCursor(textX, y);
  display_.print(text);
}

void DisplayUi::drawCenteredTextTriplet(const char* first,
                                        const char* second,
                                        const char* third,
                                        uint8_t y)
{
  if ((first == nullptr) || (second == nullptr) || (third == nullptr)) return;
  const uint16_t textWidth = static_cast<uint16_t>(
    strlen(first) + strlen(second) + strlen(third)
  ) * 6U;
  uint8_t textX = (textWidth < OLED_WIDTH)
    ? static_cast<uint8_t>((OLED_WIDTH - textWidth) / 2U) : 0;
  display_.setTextColor(SH110X_WHITE);
  display_.setCursor(textX, y);
  display_.print(first);
  display_.print(second);
  display_.print(third);
}

void DisplayUi::drawCopyrightSymbol(uint8_t x, uint8_t y)
{
  constexpr uint8_t bitmap[7] = {
    0b0111110, 0b1000001, 0b1011101, 0b1010001,
    0b1011101, 0b1000001, 0b0111110
  };
  for (uint8_t row = 0; row < 7U; ++row) {
    for (uint8_t column = 0; column < 7U; ++column) {
      const uint8_t mask = static_cast<uint8_t>(1U << (6U - column));
      if ((bitmap[row] & mask) != 0U) {
        display_.drawPixel(x + column, y + row, SH110X_WHITE);
      }
    }
  }
}

void DisplayUi::drawCenteredCopyrightLine(uint8_t y)
{
  const uint16_t textWidth = static_cast<uint16_t>(
    strlen(FIRMWARE_AUTHOR) + 1U + strlen(FIRMWARE_CHANGED_DATE)
  ) * 6U;
  const uint16_t totalWidth = 7U + 2U + textWidth;
  uint8_t startX = (totalWidth < OLED_WIDTH)
    ? static_cast<uint8_t>((OLED_WIDTH - totalWidth) / 2U) : 0;
  drawCopyrightSymbol(startX, y);
  display_.setCursor(startX + 9U, y);
  display_.print(FIRMWARE_AUTHOR);
  display_.print(' ');
  display_.print(FIRMWARE_CHANGED_DATE);
}

void DisplayUi::drawBootProgressBar(uint32_t elapsedMs)
{
  if (!oledAvailable_) return;
  uint32_t limitedElapsedMs = elapsedMs;
  if (limitedElapsedMs > BOOT_SCREEN_TIME_MS) limitedElapsedMs = BOOT_SCREEN_TIME_MS;

  const uint8_t innerX = OLED_BOOT_PROGRESS_X + 2U;
  const uint8_t innerY = OLED_BOOT_PROGRESS_Y + 2U;
  const uint8_t innerWidth = OLED_BOOT_PROGRESS_WIDTH - 4U;
  const uint8_t innerHeight = OLED_BOOT_PROGRESS_HEIGHT - 4U;
  const uint16_t filledWidth = static_cast<uint16_t>(
    static_cast<uint32_t>(innerWidth) * limitedElapsedMs / BOOT_SCREEN_TIME_MS
  );

  display_.drawRect(OLED_BOOT_PROGRESS_X, OLED_BOOT_PROGRESS_Y,
                    OLED_BOOT_PROGRESS_WIDTH, OLED_BOOT_PROGRESS_HEIGHT,
                    SH110X_WHITE);
  display_.fillRect(innerX, innerY, innerWidth, innerHeight, SH110X_BLACK);
  if (filledWidth > 0U) {
    display_.fillRect(innerX, innerY, filledWidth, innerHeight, SH110X_WHITE);
  }
}

bool DisplayUi::isDebugBuild() const
{
  return DEBUG_ADC || DEBUG_PLL;
}

void DisplayUi::printBootBanner() const
{
  char buildDateIso[11];
  formatCompilerDateIso(FIRMWARE_BUILD_DATE_RAW, buildDateIso);

  constexpr uint8_t bootLabelWidth = 17;

  Serial.println();
  Serial.println(F("================================"));
  Serial.println(FIRMWARE_NAME);
  Serial.println(FIRMWARE_CONTROLLER);
  printPaddedLabel(Serial, "Version/build:", bootLabelWidth); Serial.print(FIRMWARE_VERSION); Serial.print(F("  ")); Serial.println(buildDateIso);
  printPaddedLabel(Serial, "Copyright:", bootLabelWidth); Serial.print(F("\xC2\xA9 ")); Serial.print(FIRMWARE_AUTHOR); Serial.print(' '); Serial.println(FIRMWARE_CHANGED_DATE);
  printPaddedLabel(Serial, "AI assistant:", bootLabelWidth); Serial.println(FIRMWARE_AI_CREDIT + 4);
  printPaddedLabel(Serial, "Board:", bootLabelWidth); Serial.println(F("SH_ADM-1"));
  printPaddedLabel(Serial, "Channel plans:", bootLabelWidth); Serial.println(CHANNEL_PLAN_COUNT);
  printPaddedLabel(Serial, "Debug build:", bootLabelWidth); Serial.println(isDebugBuild() ? F("YES") : F("NO"));
  printPaddedLabel(Serial, "ADC debug:", bootLabelWidth); Serial.println(DEBUG_ADC ? F("ON") : F("OFF"));
  printPaddedLabel(Serial, "PLL debug:", bootLabelWidth); Serial.println(DEBUG_PLL ? F("ON") : F("OFF"));
  printPaddedLabel(Serial, "MC44353 I2C:", bootLabelWidth); Serial.println(MC44353_I2C_WRITE_ENABLED ? F("ENABLED") : F("OFF (safety switch)"));
  printPaddedLabel(Serial, "Architecture:", bootLabelWidth); Serial.println(F("modular RF-system model"));
  Serial.println(F("================================"));
}

void DisplayUi::printOledDisplayWarning() const
{
  Serial.print(F("[WARNING]\tOLED display not found at I2C address 0x"));
  if (OLED_ADDRESS < 0x10U) Serial.print('0');
  Serial.print(OLED_ADDRESS, HEX);
  Serial.println(F(". Continuing with Serial output only."));
}

void DisplayUi::showBootScreen()
{
  printBootBanner();
  if (!oledAvailable_) {
    printOledDisplayWarning();
    return;
  }

  char buildDateIso[11];
  formatCompilerDateIso(FIRMWARE_BUILD_DATE_RAW, buildDateIso);
  clearOled();
  display_.setTextWrap(false);
  drawCenteredInvertedHeading(FIRMWARE_NAME);
  drawCenteredText(FIRMWARE_CONTROLLER, OLED_BOOT_CONTROLLER_Y);
  drawCenteredTextTriplet(FIRMWARE_VERSION, "  ", buildDateIso, OLED_BOOT_VERSION_Y);
  if (isDebugBuild()) drawCenteredText("DEBUG ACTIVE", OLED_BOOT_DEBUG_Y);
  drawCenteredCopyrightLine(OLED_BOOT_COPYRIGHT_Y);
  drawCenteredText(FIRMWARE_AI_CREDIT, OLED_BOOT_AI_Y);
  drawBootProgressBar(0);
  display_.display();

  const uint32_t startMs = millis();
  uint32_t elapsedMs = 0;
  while (elapsedMs < BOOT_SCREEN_TIME_MS) {
    delay(BOOT_PROGRESS_UPDATE_MS);
    elapsedMs = millis() - startMs;
    drawBootProgressBar(elapsedMs);
    display_.display();
  }
}

void DisplayUi::haltOnConfigurationError()
{
  Serial.println();
  Serial.println(F("STARTUP STOPPED: Correct channel-plan structure or MC44353 configuration and restart."));
  if (oledAvailable_) {
    clearOled();
    display_.setTextWrap(false);
    drawCenteredInvertedHeading("Configuration Error");
    display_.setCursor(0, OLED_CONTENT_START_Y);
    display_.println(F("Validation failed."));
    display_.println();
    display_.println(F("See Serial Monitor"));
    display_.println(F("for details."));
    display_.display();
  }
  while (true) delay(1000);
}

void DisplayUi::haltOnAdcCalibrationError(const AdcStats& stats)
{
  Serial.println();
  Serial.println(F("[WARNING] ADC calibration value is implausibly low."));
  Serial.print(F("          ")); printPaddedLabel(Serial, "Minimum sample:", 18); printAdcCodeAligned(Serial, stats.minimum); Serial.println();
  Serial.print(F("          ")); printPaddedLabel(Serial, "Average sample:", 18); printAdcCodeAligned(Serial, stats.average); Serial.println();
  Serial.print(F("          ")); printPaddedLabel(Serial, "Accepted minimum:", 18); printAdcCodeAligned(Serial, ADC_OPEN_MIN_PLAUSIBLE_CODE); Serial.println();
  Serial.println(F("          Check A0 contact, resistor ladder and button release state."));
  Serial.println(F("[ERROR]   Startup stopped. Correct the hardware and restart the board."));

  if (oledAvailable_) {
    clearOled();
    display_.setTextWrap(false);
    drawCenteredInvertedHeading("ADC Calibration Error");
    display_.setCursor(0, OLED_CONTENT_START_Y);
    display_.println(F("Reference too low"));
    drawAdcCodeLine("Min:", 24, stats.minimum);
    drawAdcCodeLine("Average:", 32, stats.average);
    drawAdcCodeLine("Limit:", 40, ADC_OPEN_MIN_PLAUSIBLE_CODE);
    display_.setCursor(0, OLED_STATUS_LINE_Y);
    display_.println(F("Check A0 / restart"));
    display_.display();
  }
  while (true) delay(1000);
}

void DisplayUi::showStartupCountdown(uint8_t seconds)
{
  Serial.println();
  Serial.println(F("*** ADC Calibration ***"));
  Serial.println(F("Release BOTH buttons."));
  Serial.println(F("If a button was held at boot, release it and restart the board."));

  for (int8_t remaining = static_cast<int8_t>(seconds); remaining > 0; --remaining) {
    Serial.print(F("Calibration in ")); Serial.print(remaining); Serial.println(F(" s"));
    clearOled();
    if (oledAvailable_) {
      drawCenteredInvertedHeading("ADC Calibration");
      display_.setCursor(0, OLED_CONTENT_START_Y);
      display_.println(F("RELEASE BUTTONS!"));
      display_.println(F("If held at boot:"));
      display_.println(F("restart board"));
      display_.setCursor(0, OLED_STATUS_LINE_Y);
      display_.print(F("Start in... ")); display_.print(remaining); display_.println(F(" s"));
      display_.display();
    }
    delay(1000);
  }
}

void DisplayUi::showCalibrationResult(const AdcStats& stats, uint8_t continueSeconds)
{
  Serial.println();
  for (int8_t remaining = static_cast<int8_t>(continueSeconds); remaining > 0; --remaining) {
    Serial.print(F("Continue in... ")); Serial.print(remaining); Serial.println(F(" s"));
    if (oledAvailable_) {
      clearOled();
      display_.setTextWrap(false);
      drawCenteredInvertedHeading("Calibration Done");
      drawAdcCodeLine("Min:", OLED_CONTENT_START_Y, stats.minimum);
      drawAdcCodeLine("Average:", OLED_CONTENT_START_Y + 8U, stats.average);
      drawAdcCodeLine("Max:", OLED_CONTENT_START_Y + 16U, stats.maximum);
      drawSigmaLine(OLED_CONTENT_START_Y + 24U, stats.variance);
      display_.setCursor(0, OLED_STATUS_LINE_Y);
      display_.print(F("Continue in... ")); display_.print(remaining); display_.println(F(" s"));
      display_.display();
    }
    delay(1000);
  }
  Serial.println(F("Starting channel control."));
}

void DisplayUi::showNormalOperatingScreen(const Controller& controller,
                                          const ButtonInput& buttons,
                                          ButtonState state)
{
  const ChannelEntry& selectedChannel = controller.currentChannel();
  const ChannelPlan& plan = controller.currentPlan();

  display_.clearDisplay();
  display_.setTextSize(1);
  display_.setTextWrap(false);
  drawCenteredInvertedHeading(plan.Title);
  display_.setCursor(0, OLED_CONTENT_START_Y);

  display_.print(F("Channel: ")); display_.print(selectedChannel.Name);
  display_.setCursor(OLED_BAND_COLUMN_X, OLED_CONTENT_START_Y);
  if ((selectedChannel.Band == ChannelBand::User) &&
      (selectedChannel.CustomBandName != nullptr)) {
    printTextClipped(display_, selectedChannel.CustomBandName, OLED_BAND_FIELD_MAX_CHARS);
  }
  else {
    printChannelBandName(display_, selectedChannel);
  }
  display_.println();
  display_.print(F("Video:   ")); printFrequencyMHzAligned(display_, selectedChannel.VideoCarrier_kHz); display_.println();
  display_.print(F("Audio:   ")); printFrequencyMHzAligned(display_, controller.currentAudioCarrier_kHz()); display_.println();
  display_.println();
  display_.print(F("Button:  ")); display_.println(buttons.buttonName(state));

  const uint16_t position = controller.currentChannelIndex() + 1U;
  display_.print(F("Pos:     "));
  if (position < 100U) display_.print(' ');
  if (position < 10U) display_.print(' ');
  display_.print(position);
  display_.print('/');
  display_.println(plan.ChannelCount);
  display_.display();
}

void DisplayUi::showMC44353PLLDebugScreen(const Controller& controller,
                                          const ButtonInput& buttons,
                                          ButtonState state)
{
  const ChannelEntry& selectedChannel = controller.currentChannel();
  const MC44353Driver& device = controller.device();
  const MC44353State& ds = device.state();

  display_.clearDisplay();
  display_.setTextSize(1);
  display_.setTextWrap(false);
  drawCenteredInvertedHeading("MC44353 PLL");

  display_.setCursor(0, OLED_CONTENT_START_Y);
  // Fixed columns: channel-name length must not move the MHz field.
  display_.print(F("Ch:"));
  printTextLeftAligned(display_, selectedChannel.Name, 3);
  display_.print(F("   "));
  printFrequencyMHzWithWholeWidth(display_, selectedChannel.VideoCarrier_kHz, 3); display_.println();

  // Fixed columns: decimal digit count of N must not move the hexadecimal field.
  display_.print(F("N:"));
  if (device.isPLLDataValid(ds.PLL)) {
    printUnsignedRightAligned(display_, ds.PLL.DividerN, 4);
    display_.print(F("   "));
    printHex3(display_, static_cast<uint16_t>(ds.PLL.DividerN));
  }
  else display_.print(F("INVALID"));
  display_.println();

  display_.print(F("C1:"));
  if (ds.RegistersValid) {
    printHex2(display_, ds.Registers.C1); display_.print(F(" C0:")); printHex2(display_, ds.Registers.C0);
  }
  else display_.print(F("-- C0:--"));
  display_.println();

  display_.print(F("FM:"));
  if (ds.RegistersValid) {
    printHex2(display_, ds.Registers.FM); display_.print(F(" FL:")); printHex2(display_, ds.Registers.FL);
  }
  else display_.print(F("-- FL:--"));
  display_.println();

  display_.print(F("Snd:")); printFrequencyMHzWithWholeWidth(display_, static_cast<uint32_t>(selectedChannel.AudioCarrierOffset_kHz), 1);
  display_.print(F(" TP:")); display_.println(MC44353_TEST_PATTERN_ENABLED ? F("ON") : F("OFF"));
  display_.print(F("I2C:")); device.printI2CStatusCompact(display_);
  display_.print(F(" Btn:")); display_.println(buttons.buttonName(state));
  display_.display();
}

void DisplayUi::showMC44353I2CErrorScreen(const Controller& controller)
{
  const ChannelEntry& selectedChannel = controller.currentChannel();
  const MC44353Driver& device = controller.device();
  const MC44353State& ds = device.state();

  display_.clearDisplay();
  display_.setTextSize(1);
  display_.setTextWrap(false);
  drawCenteredInvertedHeading("MC44353 I2C Error");
  display_.setCursor(0, OLED_CONTENT_START_Y);
  display_.print(F("Channel: ")); display_.println(selectedChannel.Name);
  display_.print(F("Address: 0x")); if (MC44353_I2C_ADDRESS < 0x10U) display_.print('0'); display_.println(MC44353_I2C_ADDRESS, HEX);
  display_.print(F("Wire result: ")); display_.println(ds.WireResult);
  display_.println(device.wireResultText(ds.WireResult));
  display_.println(F("No PLL lock info"));
  display_.setCursor(0, OLED_STATUS_LINE_Y);
  display_.println(F("See Serial Monitor"));
  display_.display();
}

void DisplayUi::showOperatingScreen(const Controller& controller,
                                    const ButtonInput& buttons,
                                    ButtonState state)
{
  if (!oledAvailable_) return;
  const MC44353State& ds = controller.device().state();
  if (MC44353_I2C_WRITE_ENABLED && ds.I2CStatus == MC44353I2CStatus::Error) {
    showMC44353I2CErrorScreen(controller);
    return;
  }
  if (DEBUG_PLL) {
    showMC44353PLLDebugScreen(controller, buttons, state);
    return;
  }
  showNormalOperatingScreen(controller, buttons, state);
}

void DisplayUi::showAdcRuntimeFault(uint16_t adcCode, const ButtonInput& buttons)
{
  Serial.println();
  Serial.println(F("[WARNING] ADC input remained below the plausible button range."));
  printPaddedLabel(Serial, "ADC value:", 18); printAdcCodeAligned(Serial, adcCode); Serial.println();
  printPaddedLabel(Serial, "Runtime minimum:", 18); printAdcCodeAligned(Serial, buttons.runtimeMinimum()); Serial.println();
  printPaddedLabel(Serial, "Reference:", 18); printAdcCodeAligned(Serial, buttons.reference()); Serial.println();
  Serial.println(F("          Button input disabled; controller keeps running."));
  Serial.println(F("          Reconnect A0 and release both buttons for automatic recovery."));

  if (oledAvailable_) {
    clearOled();
    display_.setTextWrap(false);
    drawCenteredInvertedHeading("ADC Runtime Fault");
    display_.setCursor(0, OLED_CONTENT_START_Y);
    display_.println(F("ADC input too low"));
    drawAdcCodeLine("ADC:", 24, adcCode);
    drawAdcCodeLine("Limit:", 32, buttons.runtimeMinimum());
    drawAdcCodeLine("Ref:", 40, buttons.reference());
    display_.setCursor(0, OLED_STATUS_LINE_Y);
    display_.println(F("Waiting for A0..."));
    display_.display();
  }
}

void DisplayUi::showChannelPlanMenu(uint8_t selectedPlanIndex)
{
  if (!oledAvailable_) return;
  clearOled();
  display_.setTextWrap(false);
  drawCenteredInvertedHeading("Channel Plan");
  display_.setCursor(0, OLED_CONTENT_START_Y);

  for (uint8_t i = 0; i < CHANNEL_PLAN_COUNT; ++i) {
    display_.print(i == selectedPlanIndex ? F("> ") : F("  "));
    const char* menuName = channelPlanAt(i).MenuName;
    const size_t menuNameLength = strlen(menuName);
    if (menuNameLength < OLED_CHANNEL_PLAN_MENU_WIDTH_CHARS) {
      for (uint8_t space = 0;
           space < OLED_CHANNEL_PLAN_MENU_WIDTH_CHARS - menuNameLength;
           ++space) {
        display_.print(' ');
      }
    }
    display_.println(menuName);
  }

  display_.setCursor(0, 48);
  display_.println(F("UP/DOWN: Select"));
  display_.println(F("Hold BOTH: Confirm"));
  display_.display();
}
