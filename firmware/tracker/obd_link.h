// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// ESP-NOW link to the OBD-II node. Every valid frame also counts as the
// heartbeat that keeps the tracker awake.
#pragma once

#include "obd_packet.h"

struct ObdSnapshot {
  ObdPacket data;
  bool      received;  // at least one frame since boot
  bool      fresh;     // last frame is younger than OBD_FRESH_MS
};

void obdLinkBegin();
void obdLinkService();  // call from loop(): prints frames, runs fuel check 2

ObdSnapshot obdSnapshot();

// Time since the last frame, or since boot when there was none yet.
uint32_t obdSilenceMs();
bool obdSeen();
