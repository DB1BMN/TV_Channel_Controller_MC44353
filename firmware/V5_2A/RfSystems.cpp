#include "RfSystems.h"

namespace {
constexpr RfSystemDefinition RF_SYSTEM_B = {
  RfSystem::B, 7000, 1250, +5500
};

constexpr RfSystemDefinition RF_SYSTEM_G = {
  RfSystem::G, 8000, 1250, +5500
};

constexpr RfSystemDefinition RF_SYSTEM_D = {
  RfSystem::D, 8000, 1250, +6500
};

constexpr RfSystemDefinition RF_SYSTEM_K = {
  RfSystem::K, 8000, 1250, +6500
};
}

const RfSystemDefinition* rfSystemDefinition(RfSystem system)
{
  switch (system) {
    case RfSystem::B: return &RF_SYSTEM_B;
    case RfSystem::G: return &RF_SYSTEM_G;
    case RfSystem::D: return &RF_SYSTEM_D;
    case RfSystem::K: return &RF_SYSTEM_K;
  }
  return nullptr;
}

const char* rfSystemName(RfSystem system)
{
  switch (system) {
    case RfSystem::B: return "B";
    case RfSystem::G: return "G";
    case RfSystem::D: return "D";
    case RfSystem::K: return "K";
  }
  return "?";
}

bool isValidRfSystem(RfSystem system)
{
  return rfSystemDefinition(system) != nullptr;
}

bool buildTuneRequest(const ChannelEntry& channel, TuneRequest& request)
{
  const RfSystemDefinition* definition = rfSystemDefinition(channel.System);
  if (definition == nullptr) return false;

  if (channel.VideoCarrier_kHz < definition->VideoCarrierFromLowerEdge_kHz) {
    return false;
  }

  const uint32_t lowerEdge_kHz =
    channel.VideoCarrier_kHz - definition->VideoCarrierFromLowerEdge_kHz;
  const uint32_t halfBandwidth_kHz = definition->ChannelBandwidth_kHz / 2U;

  request.ChannelName = channel.Name;
  request.VideoCarrier_kHz = channel.VideoCarrier_kHz;
  request.AudioCarrierOffset_kHz = channel.AudioCarrierOffset_kHz;
  request.System = channel.System;
  request.ChannelCenter_kHz = lowerEdge_kHz + halfBandwidth_kHz;
  request.ChannelBandwidth_kHz = definition->ChannelBandwidth_kHz;
  return true;
}

bool audioOffsetMatchesRfSystem(const ChannelEntry& channel)
{
  const RfSystemDefinition* definition = rfSystemDefinition(channel.System);
  if (definition == nullptr) return false;
  return channel.AudioCarrierOffset_kHz == definition->ExpectedAudioOffset_kHz;
}
