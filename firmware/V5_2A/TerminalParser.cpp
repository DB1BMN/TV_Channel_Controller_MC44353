#include "TerminalParser.h"

#include "FirmwareConfig.h"
#include "Controller.h"
#include "ButtonInput.h"
#include "MC44353Driver.h"
#include "DisplayUi.h"
#include "ChannelPlans.h"
#include "RfSystems.h"
#include "Formatting.h"

#include <cstdlib>
#include <cstring>

namespace {
constexpr uint8_t PLAN_INDEX_WIDTH = 3;
constexpr uint8_t PLAN_NAME_WIDTH = 14;
constexpr uint8_t PLAN_ENTRIES_WIDTH = 7;
constexpr uint8_t PLAN_INITIAL_WIDTH = 8;

constexpr uint8_t CHANNEL_POSITION_WIDTH = 4;
constexpr uint8_t CHANNEL_NAME_WIDTH = 8;
constexpr uint8_t CHANNEL_SYSTEM_WIDTH = 3;
constexpr uint8_t CHANNEL_BAND_WIDTH = 18;
constexpr uint8_t CHANNEL_FREQUENCY_WIDTH = 10;
constexpr uint8_t CHANNEL_AUDIO_OFFSET_WIDTH = 12;
constexpr uint8_t CHANNEL_BANDWIDTH_WIDTH = 8;

constexpr uint8_t SYSTEM_NAME_WIDTH = 5;
constexpr uint8_t SYSTEM_VALUE_WIDTH = 16;
constexpr uint8_t SYSTEM_VC_OFFSET_WIDTH = 29;
constexpr uint8_t SYSTEM_AUDIO_OFFSET_WIDTH = 27;

const RfSystem TERMINAL_RF_SYSTEMS[] = {
  RfSystem::B,
  RfSystem::G,
  RfSystem::D,
  RfSystem::K
};
}

TerminalParser::TerminalParser(Stream& terminal,
                               Controller& controller,
                               ButtonInput& buttons,
                               MC44353Driver& device,
                               const DisplayUi& ui)
  : terminal_(terminal),
    controller_(controller),
    buttons_(buttons),
    device_(device),
    ui_(ui)
{
}

void TerminalParser::begin()
{
  lineLength_ = 0;
  lineOverflow_ = false;
  terminal_.println();
  terminal_.println(F("*** Serial Terminal Ready ***"));
  terminal_.println(F("Commands are case-insensitive. Type HELP or ? for a command list."));
}

TerminalAction TerminalParser::poll()
{
  while (terminal_.available() > 0) {
    const char c = static_cast<char>(terminal_.read());

    if ((c == '\r') || (c == '\n')) {
      if (lineOverflow_) {
        terminal_.println();
        terminal_.println(F("ERROR: Command line too long; input discarded."));
        terminal_.print(F("Maximum line length: "));
        terminal_.print(TERMINAL_LINE_BUFFER_SIZE - 1U);
        terminal_.println(F(" characters."));
        lineLength_ = 0;
        lineOverflow_ = false;
        continue;
      }

      if (lineLength_ == 0U) continue;

      lineBuffer_[lineLength_] = '\0';
      lineLength_ = 0;
      TerminalAction action = dispatchLine(lineBuffer_);
      if (action != TerminalAction::None) return action;
      continue;
    }

    if ((c == '\b') || (static_cast<uint8_t>(c) == 0x7FU)) {
      if (!lineOverflow_ && (lineLength_ > 0U)) --lineLength_;
      continue;
    }

    if (lineOverflow_) continue;

    if (lineLength_ >= TERMINAL_LINE_BUFFER_SIZE - 1U) {
      lineOverflow_ = true;
      continue;
    }

    lineBuffer_[lineLength_++] = c;
  }

  return TerminalAction::None;
}

bool TerminalParser::isSpace(char c)
{
  return (c == ' ') || (c == '\t');
}

char TerminalParser::asciiUpper(char c)
{
  // The terminal grammar is deliberately ASCII-only.  A tiny local conversion
  // keeps command matching deterministic on the embedded target, avoids locale
  // dependencies, and avoids the signed-char caveat of the C/C++ toupper() API.
  // User-entered free text is not modified; this helper is only used for names.
  if ((c >= 'a') && (c <= 'z')) return static_cast<char>(c - ('a' - 'A'));
  return c;
}

bool TerminalParser::equalsIgnoreCase(const char* left, const char* right)
{
  if ((left == nullptr) || (right == nullptr)) return false;
  while ((*left != '\0') && (*right != '\0')) {
    if (asciiUpper(*left) != asciiUpper(*right)) return false;
    ++left;
    ++right;
  }
  return (*left == '\0') && (*right == '\0');
}

char* TerminalParser::trim(char* text)
{
  if (text == nullptr) return text;
  while (isSpace(*text)) ++text;

  char* end = text + strlen(text);
  while ((end > text) && isSpace(*(end - 1))) --end;
  *end = '\0';
  return text;
}

void TerminalParser::stripOptionalQuotes(char*& text)
{
  if ((text == nullptr) || (text[0] == '\0')) return;
  const size_t length = strlen(text);
  if (length < 2U) return;

  const char first = text[0];
  const char last = text[length - 1U];
  if (((first == '"') && (last == '"')) ||
      ((first == '\'') && (last == '\''))) {
    text[length - 1U] = '\0';
    ++text;
  }
}

TerminalAction TerminalParser::dispatchLine(char* line)
{
  char* command = trim(line);
  if ((command == nullptr) || (command[0] == '\0')) return TerminalAction::None;

  char* arguments = command;
  while ((*arguments != '\0') && !isSpace(*arguments)) ++arguments;
  if (*arguments != '\0') {
    *arguments = '\0';
    ++arguments;
    arguments = trim(arguments);
  }
  else {
    arguments = command + strlen(command);
  }

  if (equalsIgnoreCase(command, "?") || equalsIgnoreCase(command, "HELP")) {
    if (arguments[0] == '\0') printGeneralHelp();
    else printCommandHelp(arguments);
    return TerminalAction::None;
  }

  if (equalsIgnoreCase(command, "VERSION")) {
    if (requireNoArguments("VERSION", arguments)) printVersion();
    return TerminalAction::None;
  }

  if (equalsIgnoreCase(command, "STATUS")) {
    if (requireNoArguments("STATUS", arguments)) printStatus();
    return TerminalAction::None;
  }

  if (equalsIgnoreCase(command, "RESTART") || equalsIgnoreCase(command, "REBOOT")) {
    if (!requireNoArguments(command, arguments)) return TerminalAction::None;
    terminal_.println();
    terminal_.println(F("Restarting controller..."));
    return TerminalAction::Restart;
  }

  if (equalsIgnoreCase(command, "BUTTONS")) {
    if (arguments[0] == '\0') {
      printButtons();
      return TerminalAction::None;
    }
    if (equalsIgnoreCase(arguments, "CALIBRATE")) {
      terminal_.println();
      terminal_.println(F("Button calibration requested."));
      return TerminalAction::CalibrateButtons;
    }

    terminal_.print(F("Unknown BUTTONS subcommand: "));
    terminal_.println(arguments);
    terminal_.println(F("Type HELP BUTTONS for usage."));
    return TerminalAction::None;
  }

  if (equalsIgnoreCase(command, "I2C")) {
    if (requireNoArguments("I2C", arguments)) printI2C();
    return TerminalAction::None;
  }

  if (equalsIgnoreCase(command, "PLANS")) {
    if (requireNoArguments("PLANS", arguments)) printPlans();
    return TerminalAction::None;
  }

  if (equalsIgnoreCase(command, "CHANNELS")) {
    printChannels(arguments);
    return TerminalAction::None;
  }

  if (equalsIgnoreCase(command, "SYSTEMS")) {
    if (requireNoArguments("SYSTEMS", arguments)) printSystems();
    return TerminalAction::None;
  }

  terminal_.println();
  terminal_.print(F("Unknown command: "));
  terminal_.println(command);
  terminal_.println(F("Type HELP for a list of commands."));
  return TerminalAction::None;
}

bool TerminalParser::requireNoArguments(const char* command, const char* arguments)
{
  if ((arguments == nullptr) || (arguments[0] == '\0')) return true;
  terminal_.println();
  terminal_.print(command);
  terminal_.println(F(" does not accept arguments."));
  terminal_.print(F("Type HELP "));
  terminal_.print(command);
  terminal_.println(F(" for usage."));
  return false;
}

void TerminalParser::printGeneralHelp()
{
  terminal_.println();
  terminal_.println(F("Available commands:"));
  terminal_.println();
  terminal_.println(F("  HELP [command]       Show command list or detailed command help"));
  terminal_.println(F("  ?                    Alias for HELP"));
  terminal_.println(F("  VERSION              Show firmware and build information"));
  terminal_.println(F("  STATUS               Show current controller state"));
  terminal_.println(F("  RESTART              Restart the ESP8266"));
  terminal_.println(F("  REBOOT               Alias for RESTART"));
  terminal_.println(F("  BUTTONS              Show ADC/button state and calibration values"));
  terminal_.println(F("  BUTTONS CALIBRATE    Recalibrate the button ADC without rebooting"));
  terminal_.println(F("  I2C                  Show configured I2C devices and addresses"));
  terminal_.println(F("  PLANS                List available channel plans"));
  terminal_.println(F("  CHANNELS [plan]      Print a channel plan without activating it"));
  terminal_.println(F("  SYSTEMS              List RF-system geometry known to the firmware"));
  terminal_.println();
  terminal_.println(F("Commands and command arguments are case-insensitive where they name"));
  terminal_.println(F("commands and plan names. Multiple spaces are accepted."));
}

void TerminalParser::printCommandHelp(const char* rawCommand)
{
  char local[TERMINAL_LINE_BUFFER_SIZE] = {};
  strncpy(local, rawCommand, sizeof(local) - 1U);
  char* command = trim(local);
  if (command[0] == '$') ++command;

  // HELP BUTTONS CALIBRATE is treated as help for the BUTTONS command family.
  char* space = command;
  while ((*space != '\0') && !isSpace(*space)) ++space;
  if (*space != '\0') *space = '\0';

  terminal_.println();

  if (equalsIgnoreCase(command, "HELP") || equalsIgnoreCase(command, "?")) {
    terminal_.println(F("HELP [command]"));
    terminal_.println(F("  Prints the command list or detailed help for one command."));
    terminal_.println(F("  Examples: HELP, help status, HELP CHANNELS"));
    return;
  }
  if (equalsIgnoreCase(command, "VERSION")) {
    terminal_.println(F("VERSION"));
    terminal_.println(F("  Prints firmware version, build date and platform information."));
    terminal_.println(F("  The controller is not restarted."));
    return;
  }
  if (equalsIgnoreCase(command, "STATUS")) {
    terminal_.println(F("STATUS"));
    terminal_.println(F("  Prints a snapshot of the state currently held by the firmware:"));
    terminal_.println(F("  active channel plan and channel, derived RF geometry, MC44353"));
    terminal_.println(F("  register/I2C state, OLED state, uptime and button ADC values."));
    terminal_.println(F("  I2C ACK confirms bus transfer only; it is not a PLL-lock flag."));
    return;
  }
  if (equalsIgnoreCase(command, "RESTART") || equalsIgnoreCase(command, "REBOOT")) {
    terminal_.println(F("RESTART"));
    terminal_.println(F("REBOOT"));
    terminal_.println(F("  Restarts the ESP8266 immediately. REBOOT is an alias for RESTART."));
    terminal_.println(F("  No confirmation prompt is used."));
    return;
  }
  if (equalsIgnoreCase(command, "BUTTONS")) {
    terminal_.println(F("BUTTONS"));
    terminal_.println(F("  Prints current ADC code, stored calibration reference, switching"));
    terminal_.println(F("  thresholds and runtime floor. The NONE/DOWN, DOWN/UP and UP/BOTH"));
    terminal_.println(F("  values are transition limits between states, not nominal ADC values."));
    terminal_.println(F("  ADC codes are shown in decimal and hex."));
    terminal_.println();
    terminal_.println(F("BUTTONS CALIBRATE"));
    terminal_.println(F("  Repeats the open-button calibration without rebooting."));
    terminal_.println(F("  Release both buttons before the countdown ends. If the ADC input"));
    terminal_.println(F("  is implausibly low, the new calibration is rejected and the old"));
    terminal_.println(F("  calibration remains active."));
    return;
  }
  if (equalsIgnoreCase(command, "I2C")) {
    terminal_.println(F("I2C"));
    terminal_.println(F("  Lists I2C devices used by this firmware and prints each configured"));
    terminal_.println(F("  address as 7-bit hex and as the 8-bit WRITE address seen by many"));
    terminal_.println(F("  logic-analyzer decoders. This command is not an I2C bus scanner."));
    return;
  }
  if (equalsIgnoreCase(command, "PLANS")) {
    terminal_.println(F("PLANS"));
    terminal_.println(F("  Lists all compiled channel plans, entry counts and initial channels."));
    terminal_.println(F("  The active plan is marked. No plan is changed."));
    return;
  }
  if (equalsIgnoreCase(command, "CHANNELS")) {
    terminal_.println(F("CHANNELS [plan]"));
    terminal_.println(F("  Prints a complete, fixed-column channel table."));
    terminal_.println(F("  Without an argument, the active plan is printed."));
    terminal_.println(F("  A plan may be selected by number, menu name or full title."));
    terminal_.println(F("  Quotation marks around names with spaces are optional."));
    terminal_.println(F("  Viewing a plan never activates it or tunes the RF device."));
    terminal_.println(F("  Examples:"));
    terminal_.println(F("    CHANNELS"));
    terminal_.println(F("    CHANNELS 2"));
    terminal_.println(F("    CHANNELS OIRT D/K"));
    terminal_.println(F("    CHANNELS \"CCIR B/G\""));
    return;
  }
  if (equalsIgnoreCase(command, "SYSTEMS")) {
    terminal_.println(F("SYSTEMS"));
    terminal_.println(F("  Lists RF-system channel geometry used to derive channel center."));
    terminal_.println(F("  'VC offset' means Video Carrier offset upward from the lower RF"));
    terminal_.println(F("  channel edge. It is not the vestigial-sideband (VSB) bandwidth."));
    return;
  }

  terminal_.print(F("Unknown command for HELP: "));
  terminal_.println(rawCommand);
  terminal_.println(F("Type HELP for a list of commands."));
}

void TerminalParser::printVersion()
{
  char buildDateIso[11];
  formatCompilerDateIso(FIRMWARE_BUILD_DATE_RAW, buildDateIso);

  terminal_.println();
  terminal_.println(F("Firmware version information"));
  terminal_.println(F("----------------------------"));
  printPaddedLabel(terminal_, "Firmware:", 18); terminal_.println(FIRMWARE_NAME);
  printPaddedLabel(terminal_, "Controller:", 18); terminal_.println(FIRMWARE_CONTROLLER);
  printPaddedLabel(terminal_, "Version:", 18); terminal_.println(FIRMWARE_VERSION);
  printPaddedLabel(terminal_, "Changed:", 18); terminal_.println(FIRMWARE_CHANGED_DATE);
  printPaddedLabel(terminal_, "Build date:", 18); terminal_.println(buildDateIso);
  printPaddedLabel(terminal_, "Build time:", 18); terminal_.println(FIRMWARE_BUILD_TIME_RAW);
  printPaddedLabel(terminal_, "Platform:", 18); terminal_.println(F("ESP8266 / WeMos D1 mini / SH_ADM-1"));
  printPaddedLabel(terminal_, "Author:", 18); terminal_.println(FIRMWARE_AUTHOR);
  printPaddedLabel(terminal_, "AI credit:", 18); terminal_.println(FIRMWARE_AI_CREDIT);
}

void TerminalParser::printUptime(uint32_t uptimeMs)
{
  const uint32_t totalSeconds = uptimeMs / 1000UL;
  const uint32_t days = totalSeconds / 86400UL;
  const uint8_t hours = static_cast<uint8_t>((totalSeconds / 3600UL) % 24UL);
  const uint8_t minutes = static_cast<uint8_t>((totalSeconds / 60UL) % 60UL);
  const uint8_t seconds = static_cast<uint8_t>(totalSeconds % 60UL);

  terminal_.print(days);
  terminal_.print(F(" d "));
  if (hours < 10U) terminal_.print('0');
  terminal_.print(hours);
  terminal_.print(':');
  if (minutes < 10U) terminal_.print('0');
  terminal_.print(minutes);
  terminal_.print(':');
  if (seconds < 10U) terminal_.print('0');
  terminal_.print(seconds);
}

void TerminalParser::printStatus()
{
  const ChannelPlan& plan = controller_.currentPlan();
  const ChannelEntry& channel = controller_.currentChannel();
  const MC44353State& deviceState = device_.state();
  const uint16_t adcCode = buttons_.readAverage();
  const ButtonState interpretedState = buttons_.classify(adcCode);
  TuneRequest request = {};
  const bool requestValid = controller_.currentTuneRequest(request);

  terminal_.println();
  terminal_.println(F("Controller status"));
  terminal_.println(F("-----------------"));
  printPaddedLabel(terminal_, "Firmware:", 21); terminal_.println(FIRMWARE_VERSION);
  printPaddedLabel(terminal_, "Uptime:", 21); printUptime(millis()); terminal_.println();
  printPaddedLabel(terminal_, "OLED:", 21); terminal_.println(ui_.available() ? F("boot init OK") : F("boot init failed"));

  terminal_.println();
  terminal_.println(F("Channel plan"));
  printPaddedLabel(terminal_, "  Active plan:", 21); terminal_.println(plan.MenuName);
  printPaddedLabel(terminal_, "  Position:", 21); terminal_.print(controller_.currentChannelIndex() + 1U); terminal_.print(F(" / ")); terminal_.println(plan.ChannelCount);
  printPaddedLabel(terminal_, "  Channel:", 21); terminal_.println(channel.Name);
  printPaddedLabel(terminal_, "  RF system:", 21); terminal_.println(rfSystemName(channel.System));
  printPaddedLabel(terminal_, "  Band:", 21); printChannelBandName(terminal_, channel); terminal_.println();

  terminal_.println();
  terminal_.println(F("RF"));
  printPaddedLabel(terminal_, "  Video Carrier:", 21); printFrequencyMHz(terminal_, channel.VideoCarrier_kHz); terminal_.println();
  printPaddedLabel(terminal_, "  Audio offset:", 21); printSignedFrequencyMHz(terminal_, channel.AudioCarrierOffset_kHz); terminal_.println();
  printPaddedLabel(terminal_, "  Audio carrier:", 21); printFrequencyMHz(terminal_, controller_.currentAudioCarrier_kHz()); terminal_.println();
  if (requestValid) {
    printPaddedLabel(terminal_, "  Channel center:", 21); printFrequencyMHz(terminal_, request.ChannelCenter_kHz); terminal_.println();
    printPaddedLabel(terminal_, "  Channel bandwidth:", 21); printFrequencyMHz(terminal_, request.ChannelBandwidth_kHz); terminal_.println();
  }
  else {
    printPaddedLabel(terminal_, "  Channel geometry:", 21); terminal_.println(F("INVALID"));
  }

  terminal_.println();
  terminal_.println(F("RF device"));
  printPaddedLabel(terminal_, "  Device:", 21); terminal_.println(F("ALPS MDLP3W104A"));
  printPaddedLabel(terminal_, "  Driver:", 21); terminal_.println(F("MC44353"));
  printPaddedLabel(terminal_, "  I2C 7-bit:", 21); printI2CAddress7Bit(terminal_, MC44353_I2C_ADDRESS); terminal_.println();
  printPaddedLabel(terminal_, "  I2C 8-bit W:", 21); printI2CAddress8BitWrite(terminal_, MC44353_I2C_ADDRESS); terminal_.println();
  printPaddedLabel(terminal_, "  Last I2C status:", 21); device_.printI2CStatusCompact(terminal_);
  if (deviceState.I2CStatus == MC44353I2CStatus::Error) {
    terminal_.print(F(" (")); terminal_.print(device_.wireResultText(deviceState.WireResult)); terminal_.print(')');
  }
  terminal_.println();
  printPaddedLabel(terminal_, "  PLL N:", 21);
  if (device_.isPLLDataValid(deviceState.PLL)) {
    terminal_.print(deviceState.PLL.DividerN);
    terminal_.print(F(" ("));
    printHex3(terminal_, static_cast<uint16_t>(deviceState.PLL.DividerN));
    terminal_.println(')');
  }
  else terminal_.println(F("INVALID"));

  if (deviceState.RegistersValid) {
    printPaddedLabel(terminal_, "  C1:", 21); printHex2(terminal_, deviceState.Registers.C1); terminal_.println();
    printPaddedLabel(terminal_, "  C0:", 21); printHex2(terminal_, deviceState.Registers.C0); terminal_.println();
    printPaddedLabel(terminal_, "  FM:", 21); printHex2(terminal_, deviceState.Registers.FM); terminal_.println();
    printPaddedLabel(terminal_, "  FL:", 21); printHex2(terminal_, deviceState.Registers.FL); terminal_.println();
  }
  terminal_.println(F("  Note: I2C ACK is not a PLL-lock indication."));

  terminal_.println();
  terminal_.println(F("Buttons / ADC"));
  printPaddedLabel(terminal_, "  Current:", 21); printAdcCodeAligned(terminal_, adcCode); terminal_.println();
  printPaddedLabel(terminal_, "  Reference:", 21); printAdcCodeAligned(terminal_, buttons_.reference()); terminal_.println();
  printPaddedLabel(terminal_, "  Runtime floor:", 21); printAdcCodeAligned(terminal_, buttons_.runtimeMinimum()); terminal_.println();
  printPaddedLabel(terminal_, "  Interpreted state:", 21); terminal_.println(buttons_.buttonName(interpretedState));
  printPaddedLabel(terminal_, "  Runtime state:", 21); terminal_.println(buttons_.runtimeInputBlocked() ? F("BLOCKED") : F("enabled"));
  printPaddedLabel(terminal_, "  Current vs floor:", 21); terminal_.println(adcCode < buttons_.runtimeMinimum() ? F("LOW") : F("OK"));
}

void TerminalParser::printButtons()
{
  const uint16_t adcCode = buttons_.readAverage();
  const ButtonState interpretedState = buttons_.classify(adcCode);

  terminal_.println();
  terminal_.println(F("Button / ADC status"));
  terminal_.println(F("-------------------"));
  printPaddedLabel(terminal_, "Current:", 20); printAdcCodeAligned(terminal_, adcCode); terminal_.println();
  printPaddedLabel(terminal_, "Reference:", 20); printAdcCodeAligned(terminal_, buttons_.reference()); terminal_.println();
  terminal_.println();
  terminal_.println(F("ADC switching limits (state boundaries):"));
  printPaddedLabel(terminal_, "  NONE/DOWN:", 20); printAdcCodeAligned(terminal_, buttons_.thresholdNoneDown()); terminal_.println();
  printPaddedLabel(terminal_, "  DOWN/UP:", 20); printAdcCodeAligned(terminal_, buttons_.thresholdDownUp()); terminal_.println();
  printPaddedLabel(terminal_, "  UP/BOTH:", 20); printAdcCodeAligned(terminal_, buttons_.thresholdUpBoth()); terminal_.println();
  printPaddedLabel(terminal_, "Runtime floor:", 20); printAdcCodeAligned(terminal_, buttons_.runtimeMinimum()); terminal_.println();
  printPaddedLabel(terminal_, "ADC internal ~:", 20); terminal_.print(buttons_.estimateInternalAdcVoltage(adcCode), 3); terminal_.println(F(" V"));
  printPaddedLabel(terminal_, "A0 external ~:", 20); terminal_.print(buttons_.estimateExternalA0Voltage(adcCode), 3); terminal_.println(F(" V"));
  printPaddedLabel(terminal_, "Interpreted state:", 20); terminal_.println(buttons_.buttonName(interpretedState));
  printPaddedLabel(terminal_, "Stable state:", 20); terminal_.println(buttons_.buttonName(buttons_.stableState()));
  printPaddedLabel(terminal_, "Runtime state:", 20); terminal_.println(buttons_.runtimeInputBlocked() ? F("BLOCKED") : F("enabled"));
  printPaddedLabel(terminal_, "Current vs floor:", 20); terminal_.println(adcCode < buttons_.runtimeMinimum() ? F("LOW") : F("OK"));
}

void TerminalParser::printI2C()
{
  const MC44353State& state = device_.state();

  terminal_.println();
  terminal_.println(F("I2C configuration"));
  terminal_.println(F("-----------------"));
  terminal_.println(F("Shared SDA/SCL bus; device drivers select their required transaction clock."));
  printPaddedLabel(terminal_, "SDA:", 21); terminal_.print(F("D2 / GPIO")); terminal_.println(4);
  printPaddedLabel(terminal_, "SCL:", 21); terminal_.print(F("D1 / GPIO")); terminal_.println(5);

  terminal_.println();
  terminal_.println(F("Devices used by this firmware:"));

  terminal_.println(F("  OLED SH1106"));
  printPaddedLabel(terminal_, "    Address 7-bit:", 23); printI2CAddress7Bit(terminal_, OLED_ADDRESS); terminal_.println();
  printPaddedLabel(terminal_, "    Address 8-bit W:", 23); printI2CAddress8BitWrite(terminal_, OLED_ADDRESS); terminal_.println();
  printPaddedLabel(terminal_, "    Transaction clock:", 23); terminal_.print(OLED_I2C_CLOCK_Hz / 1000UL); terminal_.println(F(" kHz"));
  printPaddedLabel(terminal_, "    Boot init status:", 23); terminal_.println(ui_.available() ? F("OK") : F("not available"));

  terminal_.println(F("  ALPS MDLP3W104A / MC44353"));
  printPaddedLabel(terminal_, "    Address 7-bit:", 23); printI2CAddress7Bit(terminal_, MC44353_I2C_ADDRESS); terminal_.println();
  printPaddedLabel(terminal_, "    Address 8-bit W:", 23); printI2CAddress8BitWrite(terminal_, MC44353_I2C_ADDRESS); terminal_.println();
  printPaddedLabel(terminal_, "    Transaction clock:", 23); terminal_.print(MC44353_I2C_CLOCK_Hz / 1000UL); terminal_.println(F(" kHz"));
  printPaddedLabel(terminal_, "    Last status:", 23); device_.printI2CStatusCompact(terminal_);
  if (state.I2CStatus == MC44353I2CStatus::Error) {
    terminal_.print(F(" (")); terminal_.print(device_.wireResultText(state.WireResult)); terminal_.print(')');
  }
  terminal_.println();
  terminal_.println();
  terminal_.println(F("Note: 8-bit W is the address byte including R/W=0, as commonly"));
  terminal_.println(F("shown by logic-analyzer decoders. I2C is diagnostic output only;"));
  terminal_.println(F("this command does not scan or reconfigure the bus."));
}

void TerminalParser::printPlans()
{
  terminal_.println();
  terminal_.println(F("Available channel plans"));
  terminal_.println(F("-----------------------"));
  terminal_.print(F("No.  Plan          Entries  Initial   State"));
  terminal_.println();
  printDivider('-', 46);

  for (uint8_t i = 0; i < CHANNEL_PLAN_COUNT; ++i) {
    const ChannelPlan& plan = channelPlanAt(i);
    printUnsignedRightAligned(terminal_, i + 1U, PLAN_INDEX_WIDTH);
    terminal_.print(F("  "));
    printTextLeftAligned(terminal_, plan.MenuName, PLAN_NAME_WIDTH);
    terminal_.print(F("  "));
    printUnsignedRightAligned(terminal_, plan.ChannelCount, PLAN_ENTRIES_WIDTH);
    terminal_.print(F("  "));
    printTextLeftAligned(terminal_, plan.InitialChannelName, PLAN_INITIAL_WIDTH);
    terminal_.print(F("  "));
    terminal_.println(i == controller_.currentPlanIndex() ? F("ACTIVE") : F("available"));
  }
  terminal_.println();
  terminal_.println(F("PLANS is view-only and does not change the active plan."));
}

bool TerminalParser::resolvePlan(const char* rawSelector, uint8_t& planIndex) const
{
  if ((rawSelector == nullptr) || (rawSelector[0] == '\0')) {
    planIndex = controller_.currentPlanIndex();
    return true;
  }

  char selectorBuffer[TERMINAL_LINE_BUFFER_SIZE] = {};
  strncpy(selectorBuffer, rawSelector, sizeof(selectorBuffer) - 1U);
  char* selector = trim(selectorBuffer);
  stripOptionalQuotes(selector);
  selector = trim(selector);

  char* end = nullptr;
  const unsigned long number = strtoul(selector, &end, 10);
  if ((end != selector) && (*trim(end) == '\0')) {
    if ((number >= 1UL) && (number <= CHANNEL_PLAN_COUNT)) {
      planIndex = static_cast<uint8_t>(number - 1UL);
      return true;
    }
    return false;
  }

  for (uint8_t i = 0; i < CHANNEL_PLAN_COUNT; ++i) {
    const ChannelPlan& plan = channelPlanAt(i);
    if (equalsIgnoreCase(selector, plan.MenuName) ||
        equalsIgnoreCase(selector, plan.Title)) {
      planIndex = i;
      return true;
    }
  }

  return false;
}

void TerminalParser::printChannels(const char* planSelector)
{
  uint8_t planIndex = 0;
  if (!resolvePlan(planSelector, planIndex)) {
    terminal_.println();
    terminal_.print(F("Unknown channel plan: "));
    terminal_.println((planSelector != nullptr) ? planSelector : "");
    terminal_.println(F("Use PLANS to list valid plan numbers and names."));
    return;
  }

  const ChannelPlan& plan = channelPlanAt(planIndex);
  const ChannelPlan& activePlan = controller_.currentPlan();

  terminal_.println();
  terminal_.println(F("Channel list"));
  terminal_.println(F("------------"));
  printPaddedLabel(terminal_, "Source plan:", 16); terminal_.println(plan.MenuName);
  printPaddedLabel(terminal_, "Title:", 16); terminal_.println(plan.Title);
  printPaddedLabel(terminal_, "Entries:", 16); terminal_.println(plan.ChannelCount);
  printPaddedLabel(terminal_, "Active plan:", 16); terminal_.println(activePlan.MenuName);
  printPaddedLabel(terminal_, "Operation:", 16); terminal_.println(F("VIEW ONLY - active plan and RF tuning are unchanged"));
  terminal_.println();

  terminal_.print(F(" Pos  Channel  Sys  Band               Video MHz  AudioOff MHz   Audio MHz  Center MHz    BW MHz"));
  terminal_.println();
  printDivider('-', 99);

  for (uint16_t i = 0; i < plan.ChannelCount; ++i) {
    const ChannelEntry& channel = plan.Channels[i];
    TuneRequest request = {};
    const bool requestValid = buildTuneRequest(channel, request);

    printUnsignedRightAligned(terminal_, i + 1U, CHANNEL_POSITION_WIDTH);
    terminal_.print(F("  "));
    printTextLeftAligned(terminal_, channel.Name, CHANNEL_NAME_WIDTH);
    terminal_.print(F(" "));
    printTextLeftAligned(terminal_, rfSystemName(channel.System), CHANNEL_SYSTEM_WIDTH);
    terminal_.print(F("  "));
    printChannelBandLeftAligned(terminal_, channel, CHANNEL_BAND_WIDTH);
    terminal_.print(F(" "));
    printFrequencyMHzValueRightAligned(terminal_, channel.VideoCarrier_kHz, CHANNEL_FREQUENCY_WIDTH);
    terminal_.print(F("  "));
    printSignedFrequencyMHzValueRightAligned(terminal_, channel.AudioCarrierOffset_kHz, CHANNEL_AUDIO_OFFSET_WIDTH);
    terminal_.print(F("  "));

    const int64_t audioCarrier = static_cast<int64_t>(channel.VideoCarrier_kHz) +
                                 static_cast<int64_t>(channel.AudioCarrierOffset_kHz);
    if ((audioCarrier > 0) && (audioCarrier <= static_cast<int64_t>(UINT32_MAX))) {
      printFrequencyMHzValueRightAligned(terminal_, static_cast<uint32_t>(audioCarrier), CHANNEL_FREQUENCY_WIDTH);
    }
    else printTextLeftAligned(terminal_, "INVALID", CHANNEL_FREQUENCY_WIDTH);

    terminal_.print(F("  "));
    if (requestValid) {
      printFrequencyMHzValueRightAligned(terminal_, request.ChannelCenter_kHz, CHANNEL_FREQUENCY_WIDTH);
      terminal_.print(F("  "));
      printFrequencyMHzValueRightAligned(terminal_, request.ChannelBandwidth_kHz, CHANNEL_BANDWIDTH_WIDTH);
    }
    else {
      printTextLeftAligned(terminal_, "INVALID", CHANNEL_FREQUENCY_WIDTH);
      terminal_.print(F("  "));
      printTextLeftAligned(terminal_, "INVALID", CHANNEL_BANDWIDTH_WIDTH);
    }
    terminal_.println();
  }

  terminal_.println();
  terminal_.println(F("No channel plan was activated and no RF write was performed."));
}

void TerminalParser::printSystems()
{
  terminal_.println();
  terminal_.println(F("RF systems"));
  terminal_.println(F("----------"));
  terminal_.println(F("VC offset = Video Carrier offset upward from the lower RF channel edge."));
  terminal_.println(F("It is not the vestigial-sideband (VSB) bandwidth."));
  terminal_.println();

  printTextLeftAligned(terminal_, "Sys", SYSTEM_NAME_WIDTH);
  terminal_.print(F("  "));
  printTextLeftAligned(terminal_, "Channel BW MHz", SYSTEM_VALUE_WIDTH);
  terminal_.print(F("  "));
  printTextLeftAligned(terminal_, "VC offset from lower edge MHz", SYSTEM_VC_OFFSET_WIDTH);
  terminal_.print(F("  "));
  printTextLeftAligned(terminal_, "Expected audio offset MHz", SYSTEM_AUDIO_OFFSET_WIDTH);
  terminal_.println();
  printDivider('-', 77);

  for (const RfSystem system : TERMINAL_RF_SYSTEMS) {
    const RfSystemDefinition* definition = rfSystemDefinition(system);
    if (definition == nullptr) continue;

    printTextLeftAligned(terminal_, rfSystemName(system), SYSTEM_NAME_WIDTH);
    terminal_.print(F("  "));
    printFrequencyMHzValueRightAligned(terminal_, definition->ChannelBandwidth_kHz, SYSTEM_VALUE_WIDTH);
    terminal_.print(F("  "));
    printFrequencyMHzValueRightAligned(terminal_, definition->VideoCarrierFromLowerEdge_kHz, SYSTEM_VC_OFFSET_WIDTH);
    terminal_.print(F("  "));
    printSignedFrequencyMHzValueRightAligned(terminal_, definition->ExpectedAudioOffset_kHz, SYSTEM_AUDIO_OFFSET_WIDTH);
    terminal_.println();
  }
}

void TerminalParser::printDivider(char character, uint8_t count)
{
  for (uint8_t i = 0; i < count; ++i) terminal_.print(character);
  terminal_.println();
}
