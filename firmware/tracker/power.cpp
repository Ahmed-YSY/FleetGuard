// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#include "power.h"

#include <esp_sleep.h>

#include "cellular.h"
#include "config.h"
#include "offline_store.h"
#include "payloads.h"
#include "sensors.h"

static void enterSleep(ModemSleep modemMode, uint32_t seconds) {
  eventsDrain(QUEUE_DRAIN_MS);
  gpsSaveNow();
  cellularShutdown(modemMode);
  storeLock();

  sensorsPrepareSleep();
  // A sensor that changed during the shutdown has not been reported yet. Wake
  // up again after a second so it is.
  if (sensorsRead() != sensorsCurrent()) seconds = 1;
  if (seconds > 0) esp_sleep_enable_timer_wakeup(seconds * 1000000ULL);

  Serial.flush();
  esp_deep_sleep_start();
}

void sleepParked() {
  Serial.println("[POWER] No OBD-II frame for 5 minutes, sleeping for 1 hour");
  eventsDrain(QUEUE_DRAIN_MS);

  static char json[PAYLOAD_MAX];
  buildPowerSaveJson(sensorsCurrent(), json, sizeof(json));
  bool sent = false;
  for (int i = 0; i < 5 && !sent; i++) {
    if (i > 0) delay(500);
    sent = mqttPublish(json, nullptr, 2000);
  }
  if (!sent) storeSave(json);
  Serial.printf("[POWER] Last position %s\n", sent ? "published" : "saved in flash");

  enterSleep(ModemSleep::RadioOff, POWER_SAVE_SLEEP_S);
}

void sleepIdle() {
  Serial.println("[POWER] Sleep button");
  enterSleep(ModemSleep::Idle, 0);
}

void sleepModemOff() {
  Serial.println("[POWER] Deep-sleep button");
  enterSleep(ModemSleep::PowerOff, 0);
}

void printWakeReason() {
  switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_TIMER: Serial.println("[POWER] Hourly wake-up"); break;
#if CONFIG_IDF_TARGET_ESP32
    case ESP_SLEEP_WAKEUP_EXT0:
    case ESP_SLEEP_WAKEUP_EXT1:
#else
    case ESP_SLEEP_WAKEUP_GPIO:
#endif
      Serial.println("[POWER] Woken by a sensor");
      break;
    default: Serial.println("[POWER] Cold start"); break;
  }
}
