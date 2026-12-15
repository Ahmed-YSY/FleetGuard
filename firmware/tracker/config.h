// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// FleetGuard tracker: board pins, timings and thresholds.
// Private values (SIM login, MQTT login, your own topic) go in secrets.h,
// which is git-ignored. Copy secrets.example.h to secrets.h to start.
#pragma once

#include <Arduino.h>

#if __has_include("secrets.h")
#include "secrets.h"
#endif

// ── Network ─────────────────────────────────────────────────────────────────
#ifndef CELL_APN
#define CELL_APN "internet"
#endif
#ifndef CELL_USER
#define CELL_USER ""
#endif
#ifndef CELL_PASS
#define CELL_PASS ""
#endif

// Public test broker. Anyone who knows the topic can read it, so use your own
// broker with a login for anything other than a bench test.
#ifndef MQTT_HOST
#define MQTT_HOST "broker.hivemq.com"
#endif
#ifndef MQTT_PORT
#define MQTT_PORT 1883
#endif
#ifndef MQTT_USER
#define MQTT_USER ""
#endif
#ifndef MQTT_PASS
#define MQTT_PASS ""
#endif
#ifndef MQTT_TOPIC
#define MQTT_TOPIC "fleetguard/device01/telemetry"
#endif
#ifndef DEVICE_ID
#define DEVICE_ID "fleetguard-01"
#endif

// ── Board pins ──────────────────────────────────────────────────────────────
#if CONFIG_IDF_TARGET_ESP32C3
// ESP32-C3-DevKitM-1. This is the board on the PCB in hardware/pcb.
#define PIN_MODEM_RX      18  // ESP RX, from SIM7600 TXD
#define PIN_MODEM_TX      19  // ESP TX, to SIM7600 RXD
#define PIN_MODEM_PWRKEY  4
#define PIN_SLEEP_BTN     6
#define PIN_DEEPSLEEP_BTN 9   // also the BOOT button: don't hold it at power-on
#define PIN_CASE          2   // limit switch on the tracker housing
#define PIN_FUEL_CAP      3   // limit switch on the fuel cap
#define PIN_DOOR1         1   // MC-38 reed switch, cargo door 1
#define PIN_DOOR2         10  // MC-38 reed switch, cargo door 2 (cannot wake the chip)
#define HAS_FUEL_PROBE    0   // no probe on the PCB, fuel level comes from OBD-II
#elif CONFIG_IDF_TARGET_ESP32
// ESP32-WROOM-32 DevKit, wired by hand, with an analog fuel probe.
#define PIN_MODEM_RX      12  // strapping pin: must not be HIGH at power-on
#define PIN_MODEM_TX      14
#define PIN_MODEM_PWRKEY  27
#define PIN_SLEEP_BTN     26
#define PIN_DEEPSLEEP_BTN 25
#define PIN_CASE          33
#define PIN_FUEL_CAP      32
#define PIN_DOOR1         15
#define PIN_DOOR2         18  // not an RTC pin (cannot wake the chip)
#define PIN_FUEL_PROBE    34  // must be an ADC1 pin, ADC2 stops working with Wi-Fi on
#define HAS_FUEL_PROBE    1
#else
#error "Unsupported board. Use ESP32-C3 or classic ESP32, or add your pins here."
#endif

// ── Timing ──────────────────────────────────────────────────────────────────
constexpr uint32_t TELEMETRY_MS      = 30000;  // periodic telemetry
constexpr uint32_t STATUS_PRINT_MS   = 30000;  // status box on Serial
constexpr uint32_t GPS_POLL_MS       = 30000;
constexpr uint32_t GPS_SAVE_MS       = 30000;  // limits flash wear
constexpr uint32_t LINK_CHECK_MS     = 1000;   // signal and data-link check
constexpr uint32_t MODEM_CHECK_MS    = 60000;  // "is the modem still answering"
constexpr uint32_t GPRS_RECONNECT_MS = 10000;
constexpr uint32_t MQTT_RECONNECT_MS = 5000;
constexpr uint32_t SYNC_INTERVAL_MS  = 5000;   // offline upload retry
constexpr uint32_t SYNC_SLICE_MS     = 3000;   // longest upload run per loop pass
constexpr uint32_t DEBOUNCE_MS       = 25;
constexpr uint32_t SETTLE_MS         = 8000;   // modem supply settles before interrupts go on

// ── Sleep rule ──────────────────────────────────────────────────────────────
// The OBD-II node sends a frame at least every 30 s while the engine runs.
// No frame for 5 minutes means parked: publish the position, then sleep 1 hour.
constexpr uint32_t HEARTBEAT_TIMEOUT_MS = 5UL * 60UL * 1000UL;
constexpr uint32_t POWER_SAVE_SLEEP_S   = 3600;
constexpr uint32_t OBD_FRESH_MS         = 60000;  // older OBD values are not sent
constexpr uint32_t QUEUE_DRAIN_MS       = 25000;  // time to send queued events before sleep
constexpr uint32_t WAKE_ALERT_WAIT_MS   = 90000;  // wait this long for 4G before storing a wake alert

// ── Fuel ────────────────────────────────────────────────────────────────────
constexpr float    FUEL_TANK_CAPACITY_L = 200.0f;

// Check 1: probe falls 10 % within 1 s.
constexpr uint32_t FUEL_SAMPLE_MS         = 50;  // 20 Hz
constexpr float    FUEL_THEFT_DROP_PCT    = 10.0f;
constexpr uint32_t FUEL_THEFT_WINDOW_MS   = 1000;
constexpr uint32_t FUEL_THEFT_COOLDOWN_MS = 5000;
constexpr float    FUEL_DEADBAND_PCT      = 1.0f;

// Check 2: OBD-II fuel level falls 10 % within 10 minutes.
constexpr uint32_t OBD_FUEL_WINDOW_MS = 10UL * 60UL * 1000UL;
constexpr float    OBD_FUEL_DROP_PCT  = 10.0f;

// Check 3: cap opened and the level does not rise 2 % within 5 minutes.
constexpr uint32_t FUEL_REFUEL_WINDOW_MS = 5UL * 60UL * 1000UL;
constexpr float    FUEL_REFUEL_RISE_PCT  = 2.0f;

// ── Offline storage ─────────────────────────────────────────────────────────
constexpr size_t STORE_MIN_FREE_BYTES = 51200;

// Largest JSON payload in bytes, including the terminating zero.
constexpr size_t PAYLOAD_MAX = 1024;
