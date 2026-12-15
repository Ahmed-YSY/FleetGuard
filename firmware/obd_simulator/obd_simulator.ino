// FleetGuard OBD-II simulator
// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Stands in for the OBD-II node, so the tracker can be tested without a car.
// Set values in the Serial Monitor (115200 baud, newline) and the ESP32 sends
// them to the tracker over ESP-NOW. It also repeats the last values every 30 s,
// which is the heartbeat that keeps the tracker awake.
//
// Commands   speed 60    rpm 2400   throttle 30   coolant 88   load 45
//            fuel 72.5   theft 1    send          status
//
// Runs on any ESP32. Frames are broadcast, so no MAC address is needed.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "obd_packet.h"

constexpr uint8_t  ESPNOW_CHANNEL = 1;  // same as the tracker
constexpr uint32_t HEARTBEAT_MS   = 30000;

// Alarm limits, the same as in the OBD-II node.
constexpr float LIMIT_SPEED    = 100;  // km/h
constexpr int   LIMIT_RPM      = 3500;
constexpr int   LIMIT_COOLANT  = 95;   // deg C
constexpr int   LIMIT_LOAD     = 80;   // %
constexpr int   LIMIT_THROTTLE = 80;   // %

static const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static ObdPacket packet = {0, 0, 0, 65, 0, 75, false, false, false, false, false, false, false};
static uint32_t lastSendMs = 0;

static void updateAlarms() {
  packet.alarm_speed       = packet.speed > LIMIT_SPEED;
  packet.alarm_rpm         = packet.rpm > LIMIT_RPM;
  packet.alarm_coolant     = packet.coolant_temp > LIMIT_COOLANT;
  packet.alarm_engine_load = packet.engine_load > LIMIT_LOAD;
  packet.alarm_throttle    = packet.throttle > LIMIT_THROTTLE;
  packet.alarm_fuel_theft  = packet.fuel_theft;
}

static void printPacket() {
  Serial.printf("speed %.1f km/h%s, rpm %ld%s, throttle %ld %%%s, coolant %ld C%s, load %ld %%%s, fuel %.1f %%, theft %s\n",
                packet.speed, packet.alarm_speed ? " [!]" : "", (long)packet.rpm, packet.alarm_rpm ? " [!]" : "",
                (long)packet.throttle, packet.alarm_throttle ? " [!]" : "", (long)packet.coolant_temp,
                packet.alarm_coolant ? " [!]" : "", (long)packet.engine_load, packet.alarm_engine_load ? " [!]" : "",
                packet.fuel_level, packet.fuel_theft ? "yes [!]" : "no");
}

static void sendPacket() {
  updateAlarms();
  lastSendMs = millis();
  const esp_err_t err = esp_now_send(BROADCAST, (const uint8_t*)&packet, sizeof(packet));
  if (err != ESP_OK) Serial.printf("[ESP-NOW] Send failed: %s\n", esp_err_to_name(err));
}

static void handleCommand(String line) {
  line.trim();
  line.toLowerCase();
  if (line.length() == 0) return;

  const int space = line.indexOf(' ');
  const String key = space < 0 ? line : line.substring(0, space);

  if (key == "status") {
    updateAlarms();
    printPacket();
    return;
  }
  if (key != "send") {
    if (space < 0) {
      Serial.println("Use: speed | rpm | throttle | coolant | load | fuel | theft <value>, send, status");
      return;
    }
    const float v = line.substring(space + 1).toFloat();
    if (key == "speed") packet.speed = v;
    else if (key == "rpm") packet.rpm = v;
    else if (key == "throttle") packet.throttle = v;
    else if (key == "coolant") packet.coolant_temp = v;
    else if (key == "load") packet.engine_load = v;
    else if (key == "fuel") packet.fuel_level = constrain(v, 0.0f, 100.0f);
    else if (key == "theft") packet.fuel_theft = v != 0;
    else {
      Serial.printf("Unknown value: %s\n", key.c_str());
      return;
    }
  }
  sendPacket();
  printPacket();
}

void setup() {
  Serial.begin(115200);
  delay(500);

  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) {
    Serial.println("[ESP-NOW] Init failed");
    while (true) delay(1000);
  }
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, sizeof(BROADCAST));
  peer.channel = ESPNOW_CHANNEL;
  ESP_ERROR_CHECK(esp_now_add_peer(&peer));

  Serial.printf("OBD-II simulator ready, channel %u, packet %u bytes\n", ESPNOW_CHANNEL, (unsigned)sizeof(packet));
  sendPacket();
}

void loop() {
  static String line;
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == '\n' || c == '\r') {
      handleCommand(line);
      line = "";
    } else if (line.length() < 40) {
      line += c;
    }
  }
  if (millis() - lastSendMs >= HEARTBEAT_MS) sendPacket();
}
