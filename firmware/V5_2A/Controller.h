#pragma once

#include <Arduino.h>
#include "AppTypes.h"
#include "ChannelPlans.h"
#include "MC44353Driver.h"

class Controller {
public:
  explicit Controller(MC44353Driver& device) : device_(device) {}

  void initializeChannelPositions();
  bool applyCurrentChannel();

  const ChannelPlan& currentPlan() const;
  const ChannelEntry& currentChannel() const;
  uint8_t currentPlanIndex() const { return channelPlanIndex_; }
  uint16_t currentChannelIndex() const { return channelIndex_; }
  uint32_t currentAudioCarrier_kHz() const;
  bool currentTuneRequest(TuneRequest& request) const;

  bool changeChannel(NavigationDirection direction, uint8_t steps = 1);
  bool selectPlan(uint8_t newPlanIndex);

  // High-level API reserved for the later terminal parser.  The button UI uses
  // the same controller path, so terminal commands will not bypass state sync.
  bool selectChannelIndex(uint16_t newChannelIndex);
  bool selectChannelByName(const char* channelName);

  MC44353Driver& device() { return device_; }
  const MC44353Driver& device() const { return device_; }

private:
  MC44353Driver& device_;
  uint8_t channelPlanIndex_ = 0;
  uint16_t channelIndex_ = 0;
  uint16_t savedChannelIndex_[CHANNEL_PLAN_COUNT] = {};
};
