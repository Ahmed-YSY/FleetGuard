// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Copy this file to secrets.h and fill in your own values.
// secrets.h is git-ignored, so it never reaches the repository.
#pragma once

#define CELL_APN   "internet"   // from your SIM provider
#define CELL_USER  ""
#define CELL_PASS  ""

#define MQTT_HOST  "broker.hivemq.com"
#define MQTT_PORT  1883
#define MQTT_USER  ""
#define MQTT_PASS  ""

#define MQTT_TOPIC "fleetguard/device01/telemetry"   // must match the dashboard
#define DEVICE_ID  "fleetguard-01"

// Optional: accept ESP-NOW frames from this OBD-II node only.
// #define OBD_NODE_MAC {0x24, 0x6F, 0x28, 0x00, 0x00, 0x00}
