// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#include "offline_store.h"

#include <LittleFS.h>

#include "cellular.h"
#include "config.h"

static const char* LOG_FILE    = "/telemetry.log";
static const char* UPLOAD_FILE = "/upload.log";

static SemaphoreHandle_t fsLock = nullptr;
static bool mounted = false;

// How much of /upload.log has been sent. Kept in RTC memory so an upload that
// is interrupted by deep sleep continues instead of starting over.
RTC_DATA_ATTR static uint32_t uploadPos = 0;

static bool lock(uint32_t ms) { return mounted && xSemaphoreTake(fsLock, pdMS_TO_TICKS(ms)) == pdTRUE; }
static void unlock() { xSemaphoreGive(fsLock); }

void storeBegin() {
  fsLock  = xSemaphoreCreateMutex();
  mounted = LittleFS.begin(true);
  if (!mounted) {
    Serial.println("[STORE] LittleFS failed, offline storage is off");
    return;
  }
  if (!LittleFS.exists(UPLOAD_FILE)) uploadPos = 0;
}

void storeSave(const char* json) {
  if (!lock(2000)) {
    Serial.println("[STORE] Busy, event not saved");
    return;
  }
  File f = LittleFS.open(LOG_FILE, FILE_APPEND);
  if (!f || f.println(json) == 0) Serial.println("[STORE] Write failed");
  if (f) f.close();
  unlock();
}

bool storeHasData() { return mounted && (LittleFS.exists(LOG_FILE) || LittleFS.exists(UPLOAD_FILE)); }

void storeSync() {
  if (!mqttConnected() || !storeHasData()) return;

  // Start a new batch only when the last one is finished. Renaming over an
  // unfinished /upload.log would delete events that were never sent.
  if (!lock(1000)) return;
  if (!LittleFS.exists(UPLOAD_FILE)) {
    LittleFS.rename(LOG_FILE, UPLOAD_FILE);
    uploadPos = 0;
  }
  unlock();

  File f = LittleFS.open(UPLOAD_FILE, FILE_READ);
  if (!f) return;
  if (uploadPos > f.size()) uploadPos = 0;
  f.seek(uploadPos);

  const uint32_t start = millis();
  bool finished = true;
  while (f.available()) {
    if (millis() - start > SYNC_SLICE_MS) { finished = false; break; }

    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() > 0 && !mqttPublish(line.c_str(), "buffered", 200)) { finished = false; break; }
    uploadPos = f.position();
    vTaskDelay(pdMS_TO_TICKS(10));  // lets an alarm go out between two records
  }
  f.close();

  if (finished && lock(1000)) {
    LittleFS.remove(UPLOAD_FILE);
    uploadPos = 0;
    unlock();
    Serial.println("[STORE] Offline records uploaded");
  }
}

void storeTrim() {
  if (!lock(500)) return;
  if (LittleFS.totalBytes() - LittleFS.usedBytes() < STORE_MIN_FREE_BYTES) {
    // /upload.log always holds the older records.
    const char* oldest = LittleFS.exists(UPLOAD_FILE) ? UPLOAD_FILE : LOG_FILE;
    LittleFS.remove(oldest);
    if (oldest == UPLOAD_FILE) uploadPos = 0;
    Serial.printf("[STORE] Flash nearly full, removed %s\n", oldest);
  }
  unlock();
}

static void printFile(const char* path) {
  File f = LittleFS.open(path, FILE_READ);
  while (f && f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) Serial.println(line);
  }
  if (f) f.close();
}

void storePrint() {
  if (!storeHasData()) {
    Serial.println("[STORE] No saved records");
    return;
  }
  if (!lock(1000)) return;
  Serial.println("--- saved records ---");
  if (LittleFS.exists(UPLOAD_FILE)) printFile(UPLOAD_FILE);
  if (LittleFS.exists(LOG_FILE)) printFile(LOG_FILE);
  Serial.println("---------------------");
  unlock();
}

void storeClear() {
  if (!lock(1000)) return;
  LittleFS.remove(LOG_FILE);
  LittleFS.remove(UPLOAD_FILE);
  uploadPos = 0;
  unlock();
  Serial.println("[STORE] Saved records deleted");
}

void storeLock() { lock(2000); }
