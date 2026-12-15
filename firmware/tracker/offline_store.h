// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Keeps unsent events in flash (LittleFS) and uploads them when 4G is back.
//
//   /telemetry.log  new events are added here while the network is down
//   /upload.log     the batch that is being uploaded
#pragma once

#include <Arduino.h>

void storeBegin();
void storeSave(const char* json);
bool storeHasData();
void storeSync();   // call from loop(); uploads for at most SYNC_SLICE_MS
void storeTrim();   // frees the oldest batch when flash is nearly full
void storePrint();  // "saved" command
void storeClear();  // "clear" command
void storeLock();   // finish the current write before power goes off
