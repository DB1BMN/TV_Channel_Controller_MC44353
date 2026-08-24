#include "MC44353Driver.h"
#include "FirmwareConfig.h"
#include "Formatting.h"
#include "RfSystems.h"
#include <Wire.h>

bool MC44353Driver::isPLLDataValid(const MC44353PLLData& PLLData) const
{
  return PLLData.FrequencyOnRaster && PLLData.DividerInRange;
}

MC44353PLLData MC44353Driver::calculatePLL(uint32_t videoCarrier_kHz) const
{
  MC44353PLLData result = {};

  const uint32_t rasterRemainder_kHz = videoCarrier_kHz % MC44353_PLL_STEP_kHz;
  result.FrequencyOnRaster = (rasterRemainder_kHz == 0U);
  if (!result.FrequencyOnRaster) return result;

  result.DividerN = videoCarrier_kHz / MC44353_PLL_STEP_kHz;
  result.DividerInRange =
    (result.DividerN >= MC44353_PLL_DIVIDER_MIN) &&
    (result.DividerN <= MC44353_PLL_DIVIDER_MAX);
  if (!result.DividerInRange) return result;

  const uint16_t dividerN = static_cast<uint16_t>(result.DividerN);
  result.FM = static_cast<uint8_t>((dividerN >> 6U) & 0x3FU);
  if (MC44353_TEST_PATTERN_ENABLED) result.FM |= 0x40U;

  result.FL = static_cast<uint8_t>((dividerN & 0x3FU) << 2U);
  result.FL |= static_cast<uint8_t>(MC44353_FL_X_BITS & 0x03U);
  return result;
}

bool MC44353Driver::getSoundFrequencyBits(int32_t audioCarrierOffset_kHz,
                                          uint8_t& soundFrequencyBits) const
{
  switch (audioCarrierOffset_kHz) {
    case 4500U: soundFrequencyBits = 0; return true;
    case 5500U: soundFrequencyBits = 1; return true;
    case 6000U: soundFrequencyBits = 2; return true;
    case 6500U: soundFrequencyBits = 3; return true;
  }
  soundFrequencyBits = 0;
  return false;
}

bool MC44353Driver::isSupportedAudioCarrierOffset(int32_t offset_kHz) const
{
  uint8_t ignored = 0;
  return getSoundFrequencyBits(offset_kHz, ignored);
}

bool MC44353Driver::buildRegisters(const ChannelEntry& channel,
                                   const MC44353PLLData& PLLData,
                                   MC44353Registers& registers) const
{
  if (!isPLLDataValid(PLLData)) return false;

  uint8_t soundFrequencyBits = 0;
  if (!getSoundFrequencyBits(channel.AudioCarrierOffset_kHz, soundFrequencyBits)) {
    return false;
  }

  registers.C1 = 0x80U;
  registers.C1 |= static_cast<uint8_t>(
    (MC44353_AUDIO_SENSITIVITY_STEP & 0x07U) << 4U
  );
  registers.C1 |= static_cast<uint8_t>(
    (MC44353_VIDEO_SOUND_RATIO_STEP & 0x07U) << 1U
  );
  if (MC44353_SYSTEM_L_ENABLED) registers.C1 |= 0x01U;

  registers.C0 = static_cast<uint8_t>(
    (MC44353_VIDEO_MODULATION_DEPTH_STEP & 0x07U) << 5U
  );
  registers.C0 |= static_cast<uint8_t>((soundFrequencyBits & 0x03U) << 3U);
  registers.C0 |= static_cast<uint8_t>(MC44353_TEST_MODE & 0x07U);

  registers.FM = PLLData.FM;
  registers.FL = PLLData.FL;
  return true;
}

uint8_t MC44353Driver::program(const MC44353Registers& registers) const
{
  Wire.setClock(MC44353_I2C_CLOCK_Hz);
  Wire.beginTransmission(MC44353_I2C_ADDRESS);
  Wire.write(registers.C1);
  Wire.write(registers.C0);
  Wire.write(registers.FM);
  Wire.write(registers.FL);
  return Wire.endTransmission();
}

const __FlashStringHelper* MC44353Driver::wireResultText(uint8_t result) const
{
  switch (result) {
    case 0: return F("ACK");
    case 1: return F("TX buffer error");
    case 2: return F("address NACK");
    case 3: return F("data NACK");
    case 4: return F("other I2C error");
    case 5: return F("I2C timeout");
  }
  return F("unknown I2C error");
}

void MC44353Driver::printI2CStatusCompact(Print& output) const
{
  switch (state_.I2CStatus) {
    case MC44353I2CStatus::Disabled:     output.print(F("OFF")); return;
    case MC44353I2CStatus::NotAttempted: output.print(F("WAIT")); return;
    case MC44353I2CStatus::Ack:          output.print(F("ACK")); return;
    case MC44353I2CStatus::Error:
      output.print(F("ERR"));
      output.print(state_.WireResult);
      return;
  }
  output.print(F("?"));
}

bool MC44353Driver::validateConfiguration() const
{
  bool valid = true;

  Serial.println();
  Serial.println(F("*** MC44353 Configuration Check ***"));

  if (MC44353_VIDEO_MODULATION_DEPTH_STEP > 7U) {
    Serial.println(F("ERROR: MC44353 video modulation depth step must be 0...7."));
    valid = false;
  }
  if (MC44353_AUDIO_SENSITIVITY_STEP > 7U) {
    Serial.println(F("ERROR: MC44353 audio sensitivity step must be 0...7."));
    valid = false;
  }
  if (MC44353_VIDEO_SOUND_RATIO_STEP > 7U) {
    Serial.println(F("ERROR: MC44353 video/sound carrier ratio step must be 0...7."));
    valid = false;
  }
  if (MC44353_TEST_MODE != 4U) {
    Serial.println(F("ERROR: SH_ADM-1 requires MC44353 test mode 4 (TB2..TB0 = 100)."));
    valid = false;
  }
  if (MC44353_FL_X_BITS > 3U) {
    Serial.println(F("ERROR: MC44353 FL X1/X0 bits are outside 0...3."));
    valid = false;
  }

  constexpr uint8_t checkLabelWidth = 20;
  printPaddedLabel(Serial, "I2C addr 7-bit:", checkLabelWidth); printI2CAddress7Bit(Serial, MC44353_I2C_ADDRESS); Serial.println();
  printPaddedLabel(Serial, "I2C addr 8-bit W:", checkLabelWidth); printI2CAddress8BitWrite(Serial, MC44353_I2C_ADDRESS); Serial.println();
  printPaddedLabel(Serial, "I2C write:", checkLabelWidth); Serial.println(MC44353_I2C_WRITE_ENABLED ? F("ENABLED") : F("DISABLED"));
  printPaddedLabel(Serial, "Test mode:", checkLabelWidth); Serial.println(MC44353_TEST_MODE);
  printPaddedLabel(Serial, "VMD step:", checkLabelWidth); Serial.println(MC44353_VIDEO_MODULATION_DEPTH_STEP);
  printPaddedLabel(Serial, "AMD step:", checkLabelWidth); Serial.println(MC44353_AUDIO_SENSITIVITY_STEP);
  printPaddedLabel(Serial, "V/S ratio step:", checkLabelWidth); Serial.println(MC44353_VIDEO_SOUND_RATIO_STEP);
  printPaddedLabel(Serial, "Result:", checkLabelWidth); Serial.println(valid ? F("OK") : F("FAILED"));
  return valid;
}

bool MC44353Driver::validateCompatibility(const ChannelPlan& plan) const
{
  bool allCompatible = true;
  uint16_t warningCount = 0;

  Serial.println();
  Serial.println(F("*** MC44353 Capability Report ***"));

  if ((plan.MenuName != nullptr) && (plan.MenuName[0] != '\0')) {
    Serial.print(F("Channel plan:  "));
    Serial.println(plan.MenuName);
  }

  if ((plan.Channels == nullptr) || (plan.ChannelCount == 0U)) {
    Serial.println(F("No channel entries available; capability report skipped."));
    return false;
  }

  for (uint16_t i = 0; i < plan.ChannelCount; ++i) {
    const ChannelEntry& channel = plan.Channels[i];
    const bool nameValid = (channel.Name != nullptr) && (channel.Name[0] != '\0');
    const MC44353PLLData PLLData = calculatePLL(channel.VideoCarrier_kHz);

    if (!PLLData.FrequencyOnRaster) {
      Serial.print(F("WARNING: "));
      Serial.print(nameValid ? channel.Name : "unnamed entry");
      Serial.print(F(" is not representable on the "));
      Serial.print(MC44353_PLL_STEP_kHz);
      Serial.println(F(" kHz MC44353 PLL raster."));
      allCompatible = false;
      ++warningCount;
    }
    else if (!PLLData.DividerInRange) {
      Serial.print(F("WARNING: MC44353 PLL divider N out of range at "));
      Serial.print(nameValid ? channel.Name : "unnamed entry");
      Serial.print(F(" (N="));
      Serial.print(PLLData.DividerN);
      Serial.println(F(")."));
      allCompatible = false;
      ++warningCount;
    }

    if (!isSupportedAudioCarrierOffset(channel.AudioCarrierOffset_kHz)) {
      Serial.print(F("WARNING: MC44353 cannot encode audio carrier offset at "));
      Serial.print(nameValid ? channel.Name : "unnamed entry");
      Serial.print(F(": "));
      printSignedFrequencyMHz(Serial, channel.AudioCarrierOffset_kHz);
      Serial.println(F("."));
      allCompatible = false;
      ++warningCount;
    }
  }

  Serial.print(F("Warnings:      "));
  Serial.println(warningCount);
  Serial.println(allCompatible
    ? F("Result:        all entries representable")
    : F("Result:        some entries are device-incompatible but remain selectable"));
  return allCompatible;
}

bool MC44353Driver::applyChannel(const ChannelEntry& channel)
{
  state_.PLL = calculatePLL(channel.VideoCarrier_kHz);
  state_.RegistersValid = false;
  state_.WireResult = 0;
  state_.I2CStatus = MC44353_I2C_WRITE_ENABLED
    ? MC44353I2CStatus::NotAttempted
    : MC44353I2CStatus::Disabled;

  if (!isPLLDataValid(state_.PLL)) {
    Serial.print(F("[ERROR] Current channel cannot be represented by the MC44353 PLL: "));
    Serial.println(channel.Name);
    return false;
  }

  state_.RegistersValid = buildRegisters(channel, state_.PLL, state_.Registers);
  if (!state_.RegistersValid) {
    Serial.print(F("[ERROR] MC44353 register generation failed for channel "));
    Serial.println(channel.Name);
    return false;
  }

  if (!MC44353_I2C_WRITE_ENABLED) return true;

  state_.WireResult = program(state_.Registers);
  if (state_.WireResult == 0U) {
    state_.I2CStatus = MC44353I2CStatus::Ack;
    return true;
  }

  state_.I2CStatus = MC44353I2CStatus::Error;
  Serial.println();
  Serial.print(F("[ERROR] MC44353 I2C programming failed on channel "));
  Serial.println(channel.Name);

  printPaddedLabel(Serial, "        Address 7-bit:", 26);
  printI2CAddress7Bit(Serial, MC44353_I2C_ADDRESS); Serial.println();
  printPaddedLabel(Serial, "        Address 8-bit W:", 26);
  printI2CAddress8BitWrite(Serial, MC44353_I2C_ADDRESS); Serial.println();

  printPaddedLabel(Serial, "        Wire result:", 22);
  Serial.print(state_.WireResult);
  Serial.print(F(" ("));
  Serial.print(wireResultText(state_.WireResult));
  Serial.println(')');
  Serial.println(F("        I2C ACK confirms bus transfer only; it is not a PLL-lock indication."));
  return false;
}

void MC44353Driver::printPLLCompact(Print& output) const
{
  output.print(F("  PLL N="));
  if (!isPLLDataValid(state_.PLL)) {
    output.print(F("INVALID"));
    return;
  }

  printUnsignedRightAligned(output, state_.PLL.DividerN, 4);
  if (state_.RegistersValid) {
    output.print(F("  C1=")); printHex2(output, state_.Registers.C1);
    output.print(F("  C0=")); printHex2(output, state_.Registers.C0);
  }
  output.print(F("  FM=")); printHex2(output, state_.PLL.FM);
  output.print(F("  FL=")); printHex2(output, state_.PLL.FL);
  output.print(F("  I2C=")); printI2CStatusCompact(output);
}

void MC44353Driver::printCalculationDetails(Print& output,
                                            const ChannelEntry& channel) const
{
  const MC44353PLLData PLLData = calculatePLL(channel.VideoCarrier_kHz);
  MC44353Registers registers = {};
  const bool registersValid = buildRegisters(channel, PLLData, registers);

  output.println();
  output.println(F("MC44353 PLL/register calculation (RF logic unchanged from V5.1):"));
  output.print(F("Video carrier:      ")); printFrequencyMHz(output, channel.VideoCarrier_kHz); output.println();
  output.print(F("RF system:          ")); output.println(rfSystemName(channel.System));
  output.print(F("Audio offset:       ")); printSignedFrequencyMHz(output, channel.AudioCarrierOffset_kHz); output.println();

  TuneRequest request = {};
  if (buildTuneRequest(channel, request)) {
    output.print(F("Channel center:     ")); printFrequencyMHz(output, request.ChannelCenter_kHz); output.println();
    output.print(F("Channel bandwidth:  ")); printFrequencyMHz(output, request.ChannelBandwidth_kHz); output.println();
  }
  output.print(F("Crystal frequency:  ")); printFrequencyMHz(output, MC44353_CRYSTAL_FREQUENCY_Hz / 1000U); output.println();
  output.print(F("Reference divider:  ")); output.println(MC44353_REFERENCE_DIVIDER);

  output.print(F("Reference freq.:    "));
  output.print(MC44353_REFERENCE_FREQUENCY_Hz / 1000U);
  output.print('.');
  const uint16_t referenceFraction_Hz = static_cast<uint16_t>(MC44353_REFERENCE_FREQUENCY_Hz % 1000U);
  if (referenceFraction_Hz < 100U) output.print('0');
  if (referenceFraction_Hz < 10U) output.print('0');
  output.print(referenceFraction_Hz);
  output.println(F(" kHz"));

  output.print(F("UHF prescaler:      ")); output.println(MC44353_PRESCALER);
  output.print(F("PLL raster:         ")); output.print(MC44353_PLL_STEP_kHz); output.println(F(" kHz"));

  if (!PLLData.FrequencyOnRaster) {
    output.println(F("Result:             INVALID - frequency is off raster"));
    output.println(F("I2C programming:    BLOCKED"));
    return;
  }

  output.print(F("Divider N:          ")); output.print(PLLData.DividerN);
  if (PLLData.DividerN <= 0x0FFFUL) {
    output.print(F(" (")); printHex3(output, static_cast<uint16_t>(PLLData.DividerN)); output.print(')');
  }
  output.println();

  if (!PLLData.DividerInRange) {
    output.println(F("Result:             INVALID - divider outside 17...4095"));
    output.println(F("I2C programming:    BLOCKED"));
    return;
  }

  output.print(F("N11...N0:           ")); printBinary12(output, static_cast<uint16_t>(PLLData.DividerN)); output.println();
  output.print(F("VMD step:           ")); output.println(MC44353_VIDEO_MODULATION_DEPTH_STEP);
  output.print(F("AMD step:           ")); output.println(MC44353_AUDIO_SENSITIVITY_STEP);
  output.print(F("V/S ratio step:     ")); output.println(MC44353_VIDEO_SOUND_RATIO_STEP);
  output.print(F("System L:           ")); output.println(MC44353_SYSTEM_L_ENABLED ? F("ON") : F("OFF"));
  output.print(F("Test pattern TPEN:  ")); output.println(MC44353_TEST_PATTERN_ENABLED ? F("ON") : F("OFF"));
  output.println(F("C0 test mode:       4 (TB2..TB0 = 100, inverted charge polarity)"));
  output.println(F("FL X1/X0:           00"));

  if (!registersValid) {
    output.println(F("Register result:    INVALID"));
    output.println(F("I2C programming:    BLOCKED"));
    return;
  }

  output.print(F("C1 byte:            ")); printHex2(output, registers.C1); output.println();
  output.print(F("C0 byte:            ")); printHex2(output, registers.C0); output.println();
  output.print(F("FM byte:            ")); printHex2(output, registers.FM); output.println();
  output.print(F("FL byte:            ")); printHex2(output, registers.FL); output.println();
  output.print(F("I2C address 7-bit:  ")); printI2CAddress7Bit(output, MC44353_I2C_ADDRESS); output.println();
  output.print(F("I2C address 8-bit W:")); output.print(' '); printI2CAddress8BitWrite(output, MC44353_I2C_ADDRESS); output.println();
  output.print(F("I2C programming:    "));
  output.println(MC44353_I2C_WRITE_ENABLED ? F("ENABLED") : F("DISABLED by safety switch"));
  output.println(F("NOTE: I2C ACK confirms data transfer, not PLL lock."));
}
