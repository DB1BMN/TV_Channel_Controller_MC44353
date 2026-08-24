#pragma once

#include <Arduino.h>
#include "AppTypes.h"

const RfSystemDefinition* rfSystemDefinition(RfSystem system);
const char* rfSystemName(RfSystem system);
bool isValidRfSystem(RfSystem system);
bool buildTuneRequest(const ChannelEntry& channel, TuneRequest& request);
bool audioOffsetMatchesRfSystem(const ChannelEntry& channel);
