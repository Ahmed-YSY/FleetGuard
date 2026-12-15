// Builds the JSON that goes to MQTT. The format is in docs/payload.md.
#pragma once

#include "events.h"

void buildEventJson(const Event& ev, char* out, size_t size);
void buildPowerSaveJson(const SensorState& sensors, char* out, size_t size);
