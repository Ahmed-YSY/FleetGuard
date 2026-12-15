// FleetGuard vehicle tracker
// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Reads GNSS from a SIM7600G, OBD-II data from a second ESP32 (ESP-NOW) and
// four security switches, and publishes everything over 4G with MQTT. Events
// that can't be sent are kept in flash and uploaded later. When the OBD-II
// node is silent for 5 minutes the tracker sleeps and wakes every hour, or
// when a sensor is opened.
//
// Boards: ESP32-C3-DevKitM-1 (PCB) and ESP32-WROOM-32. Pins are in config.h.
// Serial commands: "saved" prints stored records, "clear" deletes them.

#include <esp32-hal-bt.h>

#include "cellular.h"
#include "config.h"
#include "events.h"
#include "fuel.h"
#include "obd_link.h"
#include "offline_store.h"
#include "power.h"
#include "sensors.h"

static SensorState wakeAlert;
static bool wakeAlertPending = false;

static bool buttonPressed(uint8_t pin) {
  if (digitalRead(pin) != LOW) return false;
  delay(50);
  return digitalRead(pin) == LOW;
}

static void handleSerial() {
  static char line[16];
  static uint8_t len = 0;
  while (Serial.available()) {
    const char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (len < sizeof(line) - 1) line[len++] = tolower(c);
      continue;
    }
    line[len] = '\0';
    len = 0;
    if (strcmp(line, "saved") == 0) storePrint();
    else if (strcmp(line, "clear") == 0) storeClear();
  }
}

static void printStatus() {
  const GpsFix g = gpsSnapshot();
  const SensorState s = sensorsCurrent();
  const uint32_t silence = obdSilenceMs();
  const uint32_t left = silence >= HEARTBEAT_TIMEOUT_MS ? 0 : (HEARTBEAT_TIMEOUT_MS - silence) / 1000;

  Serial.println("---------------- tracker status ----------------");
  Serial.printf("Uptime     : %lu s\n", (unsigned long)(millis() / 1000));
  Serial.printf("Cellular   : %s, %d dBm\n", cellularOnline() ? "online" : modemReady() ? "searching" : "modem off",
                signalDbm());
  Serial.printf("MQTT       : %s\n", mqttConnected() ? "connected" : "disconnected");
  if (g.live || g.hadFix || g.restored) {
    Serial.printf("Position   : %.6f, %.6f (%s)\n", g.lat, g.lng, g.live ? "live" : "last known");
  } else {
    Serial.println("Position   : searching for satellites");
  }
  float pct;
  if (fuelLiveLevel(pct)) Serial.printf("Fuel       : %.1f %%\n", pct);
  else Serial.println("Fuel       : no live reading");
  Serial.printf("Case / cap : %s / %s\n", s.casing ? "sealed" : "OPEN", s.fuelCap ? "closed" : "OPEN");
  Serial.printf("Doors 1, 2 : %s, %s\n", s.door1 ? "closed" : "OPEN", s.door2 ? "closed" : "OPEN");
  Serial.printf("Queue      : %u waiting, stored in flash: %s\n", (unsigned)eventsWaiting(),
                storeHasData() ? "yes" : "no");
  Serial.printf("OBD-II     : %s, sleep in %lu s\n", obdSeen() ? "seen" : "not seen yet", (unsigned long)left);
  Serial.println("------------------------------------------------");
}

void setup() {
  Serial.begin(115200);
  btStop();
  setCpuFrequencyMhz(80);

  // Sensors first: every event carries their state, and a wake-up alert
  // depends on reading them early.
  sensorsBegin();
  printWakeReason();
  wakeAlertPending = sensorsTakeWakeChange(wakeAlert);

  storeBegin();
  cellularBegin();
  eventsBegin();
  obdLinkBegin();
  fuelBegin();

  pinMode(PIN_SLEEP_BTN, INPUT_PULLUP);
  pinMode(PIN_DEEPSLEEP_BTN, INPUT_PULLUP);

  delay(SETTLE_MS);
  sensorsStart();
  Serial.println("[SYSTEM] Ready. Commands: saved, clear");
}

void loop() {
  static uint32_t lastTelemetryMs = 0, lastStatusMs = 0, lastSyncMs = 0;

  if (buttonPressed(PIN_SLEEP_BTN)) sleepIdle();
  if (buttonPressed(PIN_DEEPSLEEP_BTN)) sleepModemOff();
  handleSerial();

  if (obdSilenceMs() > HEARTBEAT_TIMEOUT_MS && !fuelWatchNeedsPower()) sleepParked();

  cellularService();
  obdLinkService();

  // An alert from a wake-up waits for 4G, so it arrives as a live alert and
  // not as an old stored record.
  if (wakeAlertPending && (mqttConnected() || millis() > WAKE_ALERT_WAIT_MS)) {
    wakeAlertPending = false;
    postEvent(EventKind::SensorChange, wakeAlert);
  }

  if (millis() - lastSyncMs >= SYNC_INTERVAL_MS) {
    lastSyncMs = millis();
    storeSync();
  }
  if (millis() - lastTelemetryMs >= TELEMETRY_MS) {
    lastTelemetryMs = millis();
    postEvent(EventKind::Snapshot, sensorsCurrent());
  }
  if (millis() - lastStatusMs >= STATUS_PRINT_MS) {
    lastStatusMs = millis();
    printStatus();
    storeTrim();
  }
}
