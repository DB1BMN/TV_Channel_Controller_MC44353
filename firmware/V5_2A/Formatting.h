#pragma once

#include <Arduino.h>
#include "AppTypes.h"

const __FlashStringHelper* bandName(ChannelBand band);
uint8_t bandNameLength(ChannelBand band);
void printChannelBandName(Print& output, const ChannelEntry& channel);
uint8_t channelBandNameLength(const ChannelEntry& channel);

void printFrequencyMHz(Print& output, uint32_t frequency_kHz);
void printSignedFrequencyMHz(Print& output, int32_t frequency_kHz);
void printFrequencyMHzValue(Print& output, uint32_t frequency_kHz);
void printSignedFrequencyMHzValue(Print& output, int32_t frequency_kHz);
void printFrequencyMHzValueRightAligned(Print& output, uint32_t frequency_kHz, uint8_t width);
void printSignedFrequencyMHzValueRightAligned(Print& output, int32_t frequency_kHz, uint8_t width);
void printFrequencyMHzWithWholeWidth(Print& output,
                                     uint32_t frequency_kHz,
                                     uint8_t wholeMHzWidth);
void printFrequencyMHzAligned(Print& output, uint32_t frequency_kHz);
uint8_t decimalDigitCount(uint32_t value);
void printUnsignedRightAligned(Print& output, uint32_t value, uint8_t width);
void printTextLeftAligned(Print& output, const char* text, uint8_t width);
void printTextClipped(Print& output, const char* text, uint8_t maxChars);
void printChannelBandLeftAligned(Print& output,
                                 const ChannelEntry& channel,
                                 uint8_t width);
void printHex3(Print& output, uint16_t value);
void printHex2(Print& output, uint8_t value);
void printI2CAddress7Bit(Print& output, uint8_t address7Bit);
void printI2CAddress8BitWrite(Print& output, uint8_t address7Bit);
void printBinary12(Print& output, uint16_t value);
void printAdcCodeAligned(Print& output, uint16_t value);
void printOneDecimalRightAligned(Print& output, float value, uint8_t width);
void printPaddedLabel(Print& output, const char* label, uint8_t width);
void formatCompilerDateIso(const char* rawDate, char output[11]);
