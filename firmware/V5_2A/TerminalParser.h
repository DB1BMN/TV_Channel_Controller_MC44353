#pragma once

#include <Arduino.h>
#include "FirmwareConfig.h"

class Controller;
class ButtonInput;
class MC44353Driver;
class DisplayUi;

enum class TerminalAction : uint8_t {
  None,
  Restart,
  CalibrateButtons
};

class TerminalParser {
public:
  TerminalParser(Stream& terminal,
                 Controller& controller,
                 ButtonInput& buttons,
                 MC44353Driver& device,
                 const DisplayUi& ui);

  void begin();
  TerminalAction poll();

private:
  TerminalAction dispatchLine(char* line);

  void printGeneralHelp();
  void printCommandHelp(const char* command);
  void printVersion();
  void printStatus();
  void printButtons();
  void printI2C();
  void printPlans();
  void printChannels(const char* planSelector);
  void printSystems();

  bool requireNoArguments(const char* command, const char* arguments);
  bool resolvePlan(const char* selector, uint8_t& planIndex) const;

  static bool isSpace(char c);
  static char asciiUpper(char c);
  static bool equalsIgnoreCase(const char* left, const char* right);
  static char* trim(char* text);
  static void stripOptionalQuotes(char*& text);

  void printUptime(uint32_t uptimeMs);
  void printDivider(char character, uint8_t count);

  Stream& terminal_;
  Controller& controller_;
  ButtonInput& buttons_;
  MC44353Driver& device_;
  const DisplayUi& ui_;

  char lineBuffer_[TERMINAL_LINE_BUFFER_SIZE] = {};
  uint8_t lineLength_ = 0;
  bool lineOverflow_ = false;
};
