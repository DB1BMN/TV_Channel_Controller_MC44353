#pragma once

#include <Arduino.h>

enum class RfSystem : uint8_t {
  B,
  G,
  D,
  K
};

enum class ChannelBand : uint8_t {
  VhfI,
  VhfII,
  Usb,
  VhfIII,
  Osb,
  Esb,
  UhfIV,
  UhfV,
  UhfExtended,
  User
};

struct ChannelEntry {
  const char* Name;
  uint32_t VideoCarrier_kHz;
  int32_t AudioCarrierOffset_kHz;
  RfSystem System;
  ChannelBand Band;
  const char* CustomBandName;

  // Normal historical channel-plan entry.
  constexpr ChannelEntry(const char* name,
                         uint32_t videoCarrier_kHz,
                         int32_t audioCarrierOffset_kHz,
                         RfSystem system,
                         ChannelBand band)
    : Name(name),
      VideoCarrier_kHz(videoCarrier_kHz),
      AudioCarrierOffset_kHz(audioCarrierOffset_kHz),
      System(system),
      Band(band),
      CustomBandName(nullptr)
  {
  }

  // User/LAB entry with a freely chosen band label.  The technical RF system
  // remains explicit so channel geometry can still be derived by the software.
  constexpr ChannelEntry(const char* name,
                         uint32_t videoCarrier_kHz,
                         int32_t audioCarrierOffset_kHz,
                         RfSystem system,
                         const char* customBandName)
    : Name(name),
      VideoCarrier_kHz(videoCarrier_kHz),
      AudioCarrierOffset_kHz(audioCarrierOffset_kHz),
      System(system),
      Band(ChannelBand::User),
      CustomBandName(customBandName)
  {
  }
};

struct ChannelPlan {
  const char* MenuName;
  const char* Title;
  const ChannelEntry* Channels;
  uint16_t ChannelCount;
  const char* InitialChannelName;
};

struct RfSystemDefinition {
  RfSystem System;
  uint16_t ChannelBandwidth_kHz;
  uint16_t VideoCarrierFromLowerEdge_kHz;
  int32_t ExpectedAudioOffset_kHz;
};

// Device-independent, derived tuning request.  Channel tables remain compact;
// quantities such as channel center and bandwidth are generated from RfSystem.
struct TuneRequest {
  const char* ChannelName;
  uint32_t VideoCarrier_kHz;
  int32_t AudioCarrierOffset_kHz;
  RfSystem System;
  uint32_t ChannelCenter_kHz;
  uint16_t ChannelBandwidth_kHz;
};

struct AdcStats {
  uint16_t minimum;
  uint16_t average;
  uint16_t maximum;
  float variance;
};

enum class ButtonState : uint8_t {
  None,
  Down,
  Up,
  Both
};

enum class NavigationDirection : uint8_t {
  Previous,
  Next
};
