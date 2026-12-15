// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// SIM7600G: 4G data, MQTT and GNSS. All modem traffic shares one UART, so
// everything in here takes the same lock before it talks to the modem.
#pragma once

#include <Arduino.h>

struct GpsFix {
  bool     live;      // the last poll had a fix
  bool     hadFix;    // at least one fix since boot
  bool     restored;  // position loaded from flash at boot
  double   lat;
  double   lng;
  float    speedKmh;
  float    altM;
  uint32_t ageMs;     // age of the last fix, 0 when there was none
};

enum class ModemSleep {
  Idle,      // UART sleep, GNSS stays warm
  RadioOff,  // flight mode plus UART sleep
  PowerOff,  // modem switched off
};

void cellularBegin();    // slow: up to about 40 s when the modem is off
void cellularService();  // call from loop()

bool cellularOnline();   // modem answers and the data link is up
bool modemReady();
bool mqttConnected();
int  signalDbm();        // 0 = no signal

// Publishes one JSON object. type ("live", "alarm", "buffered") is added as an
// extra field; pass nullptr to leave it out.
bool mqttPublish(const char* json, const char* type, uint32_t waitMs);

GpsFix gpsSnapshot();
void gpsSaveNow();

// Closes the connection and puts the modem to sleep. Only a reboot or a wake-up
// brings it back.
void cellularShutdown(ModemSleep mode);
