// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Fuel level and the theft checks that run on the tracker.
//
//   1. Probe drop      the analog probe falls 10 % within one second
//   3. Cap, no refuel  the cap opens and the level does not rise in 5 minutes
//
// Check 2 uses the OBD-II fuel level and lives in obd_link.cpp.
#pragma once

#include <Arduino.h>

struct FuelReading {
  float pct;
  int   adc;
  float adcSmooth;
  bool  valid;  // false on boards without a probe, and before the first sample
};

void fuelBegin();
FuelReading fuelSnapshot();

// Live level: the probe, or a fresh OBD-II value. False when there is neither.
bool fuelLiveLevel(float& pct);

// Best level known, live or not. Returns -1 when nothing is known yet.
float fuelBestLevel();

// Starts check 3. basePct is the level when the cap opened, or -1.
void fuelCapOpened(float basePct);

// True while check 3 runs on a live level. The tracker stays awake for it.
bool fuelWatchNeedsPower();
