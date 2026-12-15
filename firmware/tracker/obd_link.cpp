// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#include "obd_link.h"

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "config.h"
#include "sensors.h"

static constexpr uint8_t ESPNOW_CHANNEL = 1;  // must match the OBD-II node

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static ObdPacket latest = {};
static bool      received = false;
static bool      unprinted = false;
static uint32_t  lastFrameMs = 0;
static uint32_t  bootMs = 0;

static bool hasAlarm(const ObdPacket& p) {
  return p.alarm_speed || p.alarm_rpm || p.alarm_coolant || p.alarm_engine_load || p.alarm_throttle ||
         p.alarm_fuel_theft;
}

// Runs in the Wi-Fi task: copy, queue, return. No printing here.
static void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != (int)sizeof(ObdPacket)) {
    Serial.printf("[ESP-NOW] Got %d bytes, expected %u. Flash both boards with the same obd_packet.h\n", len,
                  (unsigned)sizeof(ObdPacket));
    return;
  }
#ifdef OBD_NODE_MAC
  static const uint8_t allowed[6] = OBD_NODE_MAC;
  if (memcmp(info->src_addr, allowed, 6) != 0) return;
#else
  (void)info;
#endif

  ObdPacket p;
  memcpy(&p, data, sizeof(p));

  portENTER_CRITICAL(&mux);
  latest      = p;
  received    = true;
  unprinted   = true;
  lastFrameMs = millis();
  portEXIT_CRITICAL(&mux);

  postEvent(hasAlarm(p) ? EventKind::ObdAlarm : EventKind::ObdFrame, sensorsCurrent());
}

void obdLinkBegin() {
  bootMs = millis();
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // with Wi-Fi sleep on, frames are lost between beacons

  if (esp_now_init() != ESP_OK) {
    Serial.println("[ESP-NOW] Init failed, no OBD-II data");
    return;
  }
  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  esp_now_register_recv_cb(onReceive);
  Serial.printf("[ESP-NOW] Listening on channel %u, packet %u bytes, MAC %s\n", ESPNOW_CHANNEL,
                (unsigned)sizeof(ObdPacket), WiFi.macAddress().c_str());
}

ObdSnapshot obdSnapshot() {
  portENTER_CRITICAL(&mux);
  ObdSnapshot s = {latest, received, false};
  const uint32_t last = lastFrameMs;
  portEXIT_CRITICAL(&mux);
  // millis() is read after the timestamp, so the difference cannot underflow.
  s.fresh = s.received && millis() - last < OBD_FRESH_MS;
  return s;
}

bool obdSeen() {
  portENTER_CRITICAL(&mux);
  const bool r = received;
  portEXIT_CRITICAL(&mux);
  return r;
}

uint32_t obdSilenceMs() {
  portENTER_CRITICAL(&mux);
  const uint32_t ref = received ? lastFrameMs : bootMs;
  portEXIT_CRITICAL(&mux);
  return millis() - ref;
}

// Fuel check 2: the OBD-II level falls 10 % within 10 minutes. This one only
// prints, because the node already sends its own alarm_fuel_theft flag.
static void checkFuelDrop(float pct) {
  static float    base   = -1.0f;
  static uint32_t baseMs = 0;
  const uint32_t now = millis();

  const bool first    = base < 0;
  const bool refueled = pct > base + 1.0f;
  const bool dropped  = !first && now - baseMs <= OBD_FUEL_WINDOW_MS && base - pct >= OBD_FUEL_DROP_PCT;
  const bool expired  = now - baseMs >= OBD_FUEL_WINDOW_MS;

  if (dropped) {
    Serial.printf("[FUEL] OBD-II level fell from %.1f %% to %.1f %% in %lu s\n", base, pct,
                  (unsigned long)((now - baseMs) / 1000));
  }
  if (first || refueled || dropped || expired) {
    base   = pct;
    baseMs = now;
  }
}

void obdLinkService() {
  portENTER_CRITICAL(&mux);
  const bool      isNew = unprinted;
  const ObdPacket p     = latest;
  unprinted = false;
  portEXIT_CRITICAL(&mux);
  if (!isNew) return;

  checkFuelDrop(p.fuel_level);

  Serial.println("[OBD] Frame from the vehicle");
  Serial.printf("  Speed       : %.1f km/h%s\n", p.speed, p.alarm_speed ? "  [!]" : "");
  Serial.printf("  Engine      : %ld rpm%s\n", (long)p.rpm, p.alarm_rpm ? "  [!]" : "");
  Serial.printf("  Throttle    : %ld %%%s\n", (long)p.throttle, p.alarm_throttle ? "  [!]" : "");
  Serial.printf("  Coolant     : %ld C%s\n", (long)p.coolant_temp, p.alarm_coolant ? "  [!]" : "");
  Serial.printf("  Engine load : %ld %%%s\n", (long)p.engine_load, p.alarm_engine_load ? "  [!]" : "");
  Serial.printf("  Fuel level  : %.1f %%%s\n", p.fuel_level, p.alarm_fuel_theft ? "  [!] theft" : "");
}
