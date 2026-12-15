// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Builds the JSON that goes to MQTT. The format is in docs/payload.md.
#pragma once

#include "events.h"

void buildEventJson(const Event& ev, char* out, size_t size);
void buildPowerSaveJson(const SensorState& sensors, char* out, size_t size);
