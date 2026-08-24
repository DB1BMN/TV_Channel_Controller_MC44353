#pragma once

#include <Arduino.h>
#include "AppTypes.h"

constexpr uint8_t CHANNEL_PLAN_COUNT = 2;

const ChannelPlan& channelPlanAt(uint8_t index);
uint16_t findChannelIndex(const ChannelPlan& plan, const char* channelName);
bool isValidChannelBand(ChannelBand band);
bool validateChannelPlan(const ChannelPlan& plan);
