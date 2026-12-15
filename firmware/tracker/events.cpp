// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#include "events.h"

#include <atomic>

#include "cellular.h"
#include "config.h"
#include "offline_store.h"
#include "payloads.h"

static QueueHandle_t urgentQueue = nullptr;  // alarms and fuel theft
static QueueHandle_t normalQueue = nullptr;  // everything else
static std::atomic<int> pending{0};          // posted but not yet published or stored

static bool isUrgent(EventKind k) { return k == EventKind::ObdAlarm || k == EventKind::FuelTheft; }

void postEvent(EventKind kind, const SensorState& sensors, const FuelTheftInfo& fuel) {
  QueueHandle_t q = isUrgent(kind) ? urgentQueue : normalQueue;
  if (!q) return;
  Event ev{millis(), kind, sensors, fuel};
  // A switch change must not be lost because telemetry filled the queue.
  TickType_t wait = (kind == EventKind::SensorChange) ? pdMS_TO_TICKS(2000) : 0;
  pending++;
  if (xQueueSend(q, &ev, wait) != pdTRUE) {
    pending--;
    Serial.println("[QUEUE] Full, event dropped");
  }
}

// Alarms: three quick tries, then flash.
static void urgentTask(void*) {
  Event ev;
  static char json[PAYLOAD_MAX];
  for (;;) {
    if (xQueueReceive(urgentQueue, &ev, portMAX_DELAY) != pdTRUE) continue;
    buildEventJson(ev, json, sizeof(json));

    bool sent = false;
    for (int i = 0; i < 3 && !sent; i++) {
      if (i > 0) vTaskDelay(pdMS_TO_TICKS(150));
      sent = mqttPublish(json, "alarm", 500);
    }
    if (!sent) storeSave(json);
    pending--;
  }
}

// Telemetry and switch changes. While 4G is up it keeps retrying for 20 s, so
// a slow link does not push data to flash. It stores at once when 4G is down.
static void normalTask(void*) {
  Event ev;
  static char json[PAYLOAD_MAX];
  constexpr uint32_t PUBLISH_BUDGET_MS = 20000;
  for (;;) {
    if (xQueueReceive(normalQueue, &ev, portMAX_DELAY) != pdTRUE) continue;
    buildEventJson(ev, json, sizeof(json));

    bool sent = false;
    const uint32_t start = millis();
    while (!sent && cellularOnline() && millis() - start < PUBLISH_BUDGET_MS) {
      sent = mqttPublish(json, "live", 2000);
      if (!sent) vTaskDelay(pdMS_TO_TICKS(500));
    }
    if (!sent) storeSave(json);
    pending--;
  }
}

void eventsBegin() {
  urgentQueue = xQueueCreate(5, sizeof(Event));
  normalQueue = xQueueCreate(15, sizeof(Event));
  xTaskCreate(urgentTask, "urgent", 6144, nullptr, 6, nullptr);
  xTaskCreate(normalTask, "normal", 8192, nullptr, 3, nullptr);
}

void eventsDrain(uint32_t timeoutMs) {
  const uint32_t start = millis();
  while (pending > 0 && millis() - start < timeoutMs) delay(100);

  Event ev;
  static char json[PAYLOAD_MAX];
  while (xQueueReceive(urgentQueue, &ev, 0) == pdTRUE || xQueueReceive(normalQueue, &ev, 0) == pdTRUE) {
    buildEventJson(ev, json, sizeof(json));
    storeSave(json);
    pending--;
  }
}

size_t eventsWaiting() { return pending > 0 ? (size_t)pending.load() : 0; }
