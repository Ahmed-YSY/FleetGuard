// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// The three ways the tracker goes to sleep. All of them use deep sleep, and
// the chip restarts from setup() when it wakes up.
#pragma once

// Parked: publish a last record, radio off, wake on a sensor or after 1 hour.
void sleepParked();

// Sleep button: modem idles so GNSS stays warm. Wakes on a sensor only.
void sleepIdle();

// Deep-sleep button: modem off, lowest power. Wakes on a sensor only.
void sleepModemOff();

void printWakeReason();
