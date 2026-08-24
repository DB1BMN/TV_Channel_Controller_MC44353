#pragma once

#include <Arduino.h>
#include "AppTypes.h"

struct MC44353PLLData {
  uint32_t DividerN;
  uint8_t FM;
  uint8_t FL;
  bool FrequencyOnRaster;
  bool DividerInRange;
};

struct MC44353Registers {
  uint8_t C1;
  uint8_t C0;
  uint8_t FM;
  uint8_t FL;
};

enum class MC44353I2CStatus : uint8_t {
  Disabled,
  NotAttempted,
  Ack,
  Error
};

struct MC44353State {
  MC44353PLLData PLL = {};
  MC44353Registers Registers = {};
  bool RegistersValid = false;
  MC44353I2CStatus I2CStatus = MC44353I2CStatus::Disabled;
  uint8_t WireResult = 0;
};

class MC44353Driver {
public:
  bool validateConfiguration() const;
  bool validateCompatibility(const ChannelPlan& plan) const;
  bool applyChannel(const ChannelEntry& channel);

  MC44353PLLData calculatePLL(uint32_t videoCarrier_kHz) const;
  bool buildRegisters(const ChannelEntry& channel,
                      const MC44353PLLData& PLLData,
                      MC44353Registers& registers) const;
  bool isPLLDataValid(const MC44353PLLData& PLLData) const;

  const MC44353State& state() const { return state_; }

  const __FlashStringHelper* wireResultText(uint8_t result) const;
  void printI2CStatusCompact(Print& output) const;
  void printPLLCompact(Print& output) const;
  void printCalculationDetails(Print& output, const ChannelEntry& channel) const;

private:
  bool getSoundFrequencyBits(int32_t audioCarrierOffset_kHz,
                             uint8_t& soundFrequencyBits) const;
  bool isSupportedAudioCarrierOffset(int32_t offset_kHz) const;
  uint8_t program(const MC44353Registers& registers) const;

  MC44353State state_ = {};
};
