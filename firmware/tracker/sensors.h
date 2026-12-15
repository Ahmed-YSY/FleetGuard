// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// The four security switches: housing, fuel cap and two cargo doors.
#pragma once

#include "events.h"

// Sets up the pins and reads them. After a deep-sleep wake it also compares
// them with the state saved before sleep.
void sensorsBegin();

// Turns the pin interrupts on. Call once the modem supply has settled.
void sensorsStart();

SensorState sensorsRead();     // pins right now
SensorState sensorsCurrent();  // last debounced state

// True when something was opened while the chip slept. Fills in the state to
// report; the caller sends it once 4G is up.
bool sensorsTakeWakeChange(SensorState& out);

// Saves the state in RTC memory and arms the wake-up pins.
void sensorsPrepareSleep();
