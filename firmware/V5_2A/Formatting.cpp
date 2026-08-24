#include "Formatting.h"
#include <cstring>

const __FlashStringHelper* bandName(ChannelBand band)
{
  switch (band) {
    case ChannelBand::VhfI:        return F("VHF I");
    case ChannelBand::VhfII:       return F("VHF II");
    case ChannelBand::Usb:         return F("USB");
    case ChannelBand::VhfIII:      return F("VHF III");
    case ChannelBand::Osb:         return F("OSB");
    case ChannelBand::Esb:         return F("ESB");
    case ChannelBand::UhfIV:       return F("UHF IV");
    case ChannelBand::UhfV:        return F("UHF V");
    case ChannelBand::UhfExtended: return F("UHF EXT");
    case ChannelBand::User:        return F("USER");
  }
  return F("?");
}

uint8_t bandNameLength(ChannelBand band)
{
  switch (band) {
    case ChannelBand::VhfI:        return 5;
    case ChannelBand::VhfII:       return 6;
    case ChannelBand::Usb:         return 3;
    case ChannelBand::VhfIII:      return 7;
    case ChannelBand::Osb:         return 3;
    case ChannelBand::Esb:         return 3;
    case ChannelBand::UhfIV:       return 6;
    case ChannelBand::UhfV:        return 5;
    case ChannelBand::UhfExtended: return 7;
    case ChannelBand::User:        return 4;
  }
  return 1;
}

void printChannelBandName(Print& output, const ChannelEntry& channel)
{
  if ((channel.Band == ChannelBand::User) &&
      (channel.CustomBandName != nullptr) &&
      (channel.CustomBandName[0] != '\0')) {
    output.print(channel.CustomBandName);
    return;
  }
  output.print(bandName(channel.Band));
}

uint8_t channelBandNameLength(const ChannelEntry& channel)
{
  if ((channel.Band == ChannelBand::User) &&
      (channel.CustomBandName != nullptr)) {
    const size_t length = strlen(channel.CustomBandName);
    return length > 255U ? 255U : static_cast<uint8_t>(length);
  }
  return bandNameLength(channel.Band);
}

void printFrequencyMHz(Print& output, uint32_t frequency_kHz)
{
  const uint32_t wholeMHz = frequency_kHz / 1000UL;
  const uint16_t fractional_kHz = static_cast<uint16_t>(frequency_kHz % 1000UL);

  output.print(wholeMHz);
  output.print('.');
  if (fractional_kHz < 100U) output.print('0');
  if (fractional_kHz < 10U) output.print('0');
  output.print(fractional_kHz);
  output.print(F(" MHz"));
}

void printSignedFrequencyMHz(Print& output, int32_t frequency_kHz)
{
  int64_t value = frequency_kHz;
  if (value < 0) {
    output.print('-');
    value = -value;
  }
  else {
    output.print('+');
  }

  printFrequencyMHz(output, static_cast<uint32_t>(value));
}

void printFrequencyMHzValue(Print& output, uint32_t frequency_kHz)
{
  const uint32_t wholeMHz = frequency_kHz / 1000UL;
  const uint16_t fractional_kHz = static_cast<uint16_t>(frequency_kHz % 1000UL);

  output.print(wholeMHz);
  output.print('.');
  if (fractional_kHz < 100U) output.print('0');
  if (fractional_kHz < 10U) output.print('0');
  output.print(fractional_kHz);
}

void printSignedFrequencyMHzValue(Print& output, int32_t frequency_kHz)
{
  int64_t value = frequency_kHz;
  if (value < 0) {
    output.print('-');
    value = -value;
  }
  else {
    output.print('+');
  }
  printFrequencyMHzValue(output, static_cast<uint32_t>(value));
}

void printFrequencyMHzValueRightAligned(Print& output,
                                        uint32_t frequency_kHz,
                                        uint8_t width)
{
  const uint32_t wholeMHz = frequency_kHz / 1000UL;
  const uint8_t characters = decimalDigitCount(wholeMHz) + 4U;
  if (characters < width) {
    for (uint8_t i = characters; i < width; ++i) output.print(' ');
  }
  printFrequencyMHzValue(output, frequency_kHz);
}

void printSignedFrequencyMHzValueRightAligned(Print& output,
                                              int32_t frequency_kHz,
                                              uint8_t width)
{
  int64_t magnitude = frequency_kHz;
  if (magnitude < 0) magnitude = -magnitude;
  const uint32_t wholeMHz = static_cast<uint32_t>(magnitude) / 1000UL;
  const uint8_t characters = decimalDigitCount(wholeMHz) + 5U;
  if (characters < width) {
    for (uint8_t i = characters; i < width; ++i) output.print(' ');
  }
  printSignedFrequencyMHzValue(output, frequency_kHz);
}

void printFrequencyMHzWithWholeWidth(Print& output,
                                     uint32_t frequency_kHz,
                                     uint8_t wholeMHzWidth)
{
  const uint32_t wholeMHz = frequency_kHz / 1000UL;
  uint8_t wholeMHzDigits = 1;
  uint32_t digitValue = wholeMHz;

  while (digitValue >= 10UL) {
    digitValue /= 10UL;
    ++wholeMHzDigits;
  }

  if (wholeMHzDigits < wholeMHzWidth) {
    for (uint8_t i = wholeMHzDigits; i < wholeMHzWidth; ++i) {
      output.print(' ');
    }
  }

  printFrequencyMHz(output, frequency_kHz);
}

void printFrequencyMHzAligned(Print& output, uint32_t frequency_kHz)
{
  printFrequencyMHzWithWholeWidth(output, frequency_kHz, 3);
}

uint8_t decimalDigitCount(uint32_t value)
{
  uint8_t digits = 1;
  while (value >= 10UL) {
    value /= 10UL;
    ++digits;
  }
  return digits;
}

void printUnsignedRightAligned(Print& output, uint32_t value, uint8_t width)
{
  const uint8_t digits = decimalDigitCount(value);
  if (digits < width) {
    for (uint8_t i = digits; i < width; ++i) output.print(' ');
  }
  output.print(value);
}

void printTextLeftAligned(Print& output, const char* text, uint8_t width)
{
  if (text == nullptr) text = "";
  const uint8_t length = static_cast<uint8_t>(strlen(text));
  output.print(text);
  if (length < width) {
    for (uint8_t i = length; i < width; ++i) output.print(' ');
  }
}

void printTextClipped(Print& output, const char* text, uint8_t maxChars)
{
  if (text == nullptr) return;
  for (uint8_t i = 0; (i < maxChars) && (text[i] != '\0'); ++i) {
    output.print(text[i]);
  }
}

void printChannelBandLeftAligned(Print& output,
                                 const ChannelEntry& channel,
                                 uint8_t width)
{
  const uint8_t length = channelBandNameLength(channel);
  if (length <= width) {
    printChannelBandName(output, channel);
    for (uint8_t i = length; i < width; ++i) output.print(' ');
    return;
  }

  // Diagnostic columns stay aligned even for long user-defined band labels.
  if ((channel.Band == ChannelBand::User) &&
      (channel.CustomBandName != nullptr)) {
    printTextClipped(output, channel.CustomBandName, width);
  }
  else {
    output.print(bandName(channel.Band));
  }
}

void printHex3(Print& output, uint16_t value)
{
  output.print(F("0x"));
  if (value < 0x100U) output.print('0');
  if (value < 0x10U) output.print('0');
  output.print(value, HEX);
}

void printHex2(Print& output, uint8_t value)
{
  output.print(F("0x"));
  if (value < 0x10U) output.print('0');
  output.print(value, HEX);
}

void printI2CAddress7Bit(Print& output, uint8_t address7Bit)
{
  printHex2(output, static_cast<uint8_t>(address7Bit & 0x7FU));
}

void printI2CAddress8BitWrite(Print& output, uint8_t address7Bit)
{
  printHex2(output, static_cast<uint8_t>((address7Bit & 0x7FU) << 1U));
}

void printBinary12(Print& output, uint16_t value)
{
  for (int8_t bit = 11; bit >= 0; --bit) {
    output.print((value & (1U << bit)) != 0U ? '1' : '0');
  }
}

void printAdcCodeAligned(Print& output, uint16_t value)
{
  printUnsignedRightAligned(output, value, 4);
  output.print(F(" ("));
  printHex3(output, value);
  output.print(')');
}

void printOneDecimalRightAligned(Print& output, float value, uint8_t width)
{
  if (value < 0.0f) value = 0.0f;
  const uint32_t scaled = static_cast<uint32_t>(value * 10.0f + 0.5f);
  const uint32_t whole = scaled / 10UL;
  const uint8_t fractional = static_cast<uint8_t>(scaled % 10UL);
  const uint8_t characters = decimalDigitCount(whole) + 2U;

  if (characters < width) {
    for (uint8_t i = characters; i < width; ++i) output.print(' ');
  }

  output.print(whole);
  output.print('.');
  output.print(fractional);
}

void printPaddedLabel(Print& output, const char* label, uint8_t width)
{
  const size_t length = strlen(label);
  output.print(label);
  if (length < width) {
    for (uint8_t i = static_cast<uint8_t>(length); i < width; ++i) {
      output.print(' ');
    }
  }
}

void formatCompilerDateIso(const char* rawDate, char output[11])
{
  // __DATE__ has the fixed English form "Mmm dd yyyy". Keep conversion here
  // so Serial and OLED use the same deterministic ISO-8601 representation.
  uint8_t month = 0;
  if (strncmp(rawDate, "Jan", 3) == 0) month = 1;
  else if (strncmp(rawDate, "Feb", 3) == 0) month = 2;
  else if (strncmp(rawDate, "Mar", 3) == 0) month = 3;
  else if (strncmp(rawDate, "Apr", 3) == 0) month = 4;
  else if (strncmp(rawDate, "May", 3) == 0) month = 5;
  else if (strncmp(rawDate, "Jun", 3) == 0) month = 6;
  else if (strncmp(rawDate, "Jul", 3) == 0) month = 7;
  else if (strncmp(rawDate, "Aug", 3) == 0) month = 8;
  else if (strncmp(rawDate, "Sep", 3) == 0) month = 9;
  else if (strncmp(rawDate, "Oct", 3) == 0) month = 10;
  else if (strncmp(rawDate, "Nov", 3) == 0) month = 11;
  else if (strncmp(rawDate, "Dec", 3) == 0) month = 12;

  output[0] = rawDate[7];
  output[1] = rawDate[8];
  output[2] = rawDate[9];
  output[3] = rawDate[10];
  output[4] = '-';
  output[5] = static_cast<char>('0' + month / 10U);
  output[6] = static_cast<char>('0' + month % 10U);
  output[7] = '-';
  output[8] = rawDate[4];
  if (output[8] == ' ') output[8] = '0';
  output[9] = rawDate[5];
  output[10] = '\0';
}
