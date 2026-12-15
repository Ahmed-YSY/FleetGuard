// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Frame sent by the OBD-II node over ESP-NOW.
//
// The tracker and the OBD-II node must use the same layout. This file exists
// in firmware/tracker and firmware/obd_simulator, and CI fails if the two
// copies differ. Change both and flash both boards together.
#pragma once

#include <stdint.h>

struct __attribute__((packed)) ObdPacket {
  float   speed;         // km/h
  int32_t rpm;
  int32_t throttle;      // %
  int32_t coolant_temp;  // deg C
  int32_t engine_load;   // %
  float   fuel_level;    // %
  bool    fuel_theft;
  bool    alarm_speed;
  bool    alarm_rpm;
  bool    alarm_coolant;
  bool    alarm_engine_load;
  bool    alarm_throttle;
  bool    alarm_fuel_theft;
};

static_assert(sizeof(ObdPacket) == 31, "ObdPacket layout changed");
