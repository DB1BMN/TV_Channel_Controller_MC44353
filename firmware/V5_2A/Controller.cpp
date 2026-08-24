#include "Controller.h"
#include "RfSystems.h"

void Controller::initializeChannelPositions()
{
  for (uint8_t i = 0; i < CHANNEL_PLAN_COUNT; ++i) {
    const ChannelPlan& plan = channelPlanAt(i);
    const uint16_t initialIndex = findChannelIndex(plan, plan.InitialChannelName);
    savedChannelIndex_[i] = (initialIndex < plan.ChannelCount) ? initialIndex : 0;
  }

  channelPlanIndex_ = 0;
  channelIndex_ = savedChannelIndex_[channelPlanIndex_];
}

const ChannelPlan& Controller::currentPlan() const
{
  return channelPlanAt(channelPlanIndex_);
}

const ChannelEntry& Controller::currentChannel() const
{
  const ChannelPlan& plan = currentPlan();
  const uint16_t safeIndex = (channelIndex_ < plan.ChannelCount) ? channelIndex_ : 0;
  return plan.Channels[safeIndex];
}

uint32_t Controller::currentAudioCarrier_kHz() const
{
  const ChannelEntry& channel = currentChannel();
  const int64_t audioCarrier_kHz =
    static_cast<int64_t>(channel.VideoCarrier_kHz) +
    static_cast<int64_t>(channel.AudioCarrierOffset_kHz);

  if (audioCarrier_kHz <= 0) return 0;
  if (audioCarrier_kHz > static_cast<int64_t>(UINT32_MAX)) return UINT32_MAX;
  return static_cast<uint32_t>(audioCarrier_kHz);
}

bool Controller::currentTuneRequest(TuneRequest& request) const
{
  return buildTuneRequest(currentChannel(), request);
}

bool Controller::applyCurrentChannel()
{
  return device_.applyChannel(currentChannel());
}

bool Controller::changeChannel(NavigationDirection direction, uint8_t steps)
{
  const uint16_t channelCount = currentPlan().ChannelCount;
  if (channelCount == 0U) return false;

  if (channelIndex_ >= channelCount) channelIndex_ = 0;
  const uint16_t normalizedSteps = static_cast<uint16_t>(steps) % channelCount;

  if (direction == NavigationDirection::Next) {
    channelIndex_ = static_cast<uint16_t>((channelIndex_ + normalizedSteps) % channelCount);
  }
  else {
    channelIndex_ = static_cast<uint16_t>(
      (channelIndex_ + channelCount - normalizedSteps) % channelCount
    );
  }

  return applyCurrentChannel();
}

bool Controller::selectPlan(uint8_t newPlanIndex)
{
  if (newPlanIndex >= CHANNEL_PLAN_COUNT) return false;

  if (channelPlanIndex_ < CHANNEL_PLAN_COUNT) {
    savedChannelIndex_[channelPlanIndex_] = channelIndex_;
  }

  channelPlanIndex_ = newPlanIndex;
  channelIndex_ = savedChannelIndex_[channelPlanIndex_];

  const uint16_t channelCount = currentPlan().ChannelCount;
  if ((channelCount == 0U) || (channelIndex_ >= channelCount)) {
    channelIndex_ = 0;
  }

  return applyCurrentChannel();
}

bool Controller::selectChannelIndex(uint16_t newChannelIndex)
{
  const uint16_t channelCount = currentPlan().ChannelCount;
  if ((channelCount == 0U) || (newChannelIndex >= channelCount)) return false;
  channelIndex_ = newChannelIndex;
  return applyCurrentChannel();
}

bool Controller::selectChannelByName(const char* channelName)
{
  const uint16_t index = findChannelIndex(currentPlan(), channelName);
  if (index >= currentPlan().ChannelCount) return false;
  return selectChannelIndex(index);
}
