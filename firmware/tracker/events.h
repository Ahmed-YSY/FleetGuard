// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Events passed between tasks, and the two queues that carry them.
#pragma once

#include <Arduino.h>

// 1 = closed / OK, 0 = open / alarm, for all four sensors.
struct SensorState {
  uint8_t casing;   // "s1"   tracker housing
  uint8_t fuelCap;  // "s2"
  uint8_t door1;    // "mag1"
  uint8_t door2;    // "mag2"

  bool anyOpen() const { return !casing || !fuelCap || !door1 || !door2; }
  bool operator==(const SensorState& o) const {
    return casing == o.casing && fuelCap == o.fuelCap && door1 == o.door1 && door2 == o.door2;
  }
  bool operator!=(const SensorState& o) const { return !(*this == o); }
};

enum class EventKind : uint8_t {
  Snapshot,      // periodic telemetry, never raises an alert
  SensorChange,  // a switch really changed
  ObdFrame,      // normal OBD-II frame
  ObdAlarm,      // OBD-II frame with at least one alarm flag
  FuelTheft,     // probe drop, or cap opened without a refuel
};

struct FuelTheftInfo {
  const char* reason;  // "sensor_drop" or "cap_no_refuel"
  float       fromPct;
  float       toPct;
};

struct Event {
  uint32_t      tsMs;
  EventKind     kind;
  SensorState   sensors;
  FuelTheftInfo fuel;  // only used by FuelTheft
};

void eventsBegin();
void postEvent(EventKind kind, const SensorState& sensors, const FuelTheftInfo& fuel = {});

// Waits until queued events are published, then stores whatever is left in
// flash. Called before sleep so no event is lost.
void eventsDrain(uint32_t timeoutMs);

size_t eventsWaiting();
