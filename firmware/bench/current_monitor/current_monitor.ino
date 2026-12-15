// FleetGuard bench tool: current monitor (ESP32 + INA226)
// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Measures how much current the tracker draws, or how much the solar panel
// delivers, and counts the amp-hours. The ESP32 joins a laptop hotspot with a
// fixed address. The log is kept in RAM, so download the CSV before power-off.
//
// Wiring     INA226 VCC to 3V3, GND to GND, SDA to GPIO14, SCL to GPIO27,
//            0.1 ohm shunt between IN+ and IN-, in series with the load
// Dashboard  http://192.168.137.50 (address range of a Windows hotspot)
// Libraries  INA226 by Rob Tillaart, WebSockets by Markus Sattler

#include <Arduino.h>
#include <ESPmDNS.h>
#include <INA226.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <Wire.h>

#include "web_page.h"

// ── Config ──────────────────────────────────────────────────────────────────
const char* WIFI_SSID     = "FleetGuard";
const char* WIFI_PASSWORD = "change-me";
const char* MDNS_HOST     = "current";  // http://current.local

const IPAddress LOCAL_IP(192, 168, 137, 50);
const IPAddress GATEWAY(192, 168, 137, 1);
const IPAddress SUBNET(255, 255, 255, 0);

constexpr uint8_t PIN_SDA = 14;
constexpr uint8_t PIN_SCL = 27;

constexpr float SHUNT_OHMS    = 0.1f;    // must match the real shunt
constexpr float MAX_CURRENT_A = 0.8f;    // the INA226 clips at 81.92 mV, 0.82 A with this shunt
constexpr float NOISE_FLOOR_A = 0.001f;  // below 1 mA counts as zero, reverse current too

constexpr uint32_t SAMPLE_MS     = 100;
constexpr uint32_t RECORD_MS     = 60000;
constexpr uint32_t WIFI_RETRY_MS = 10000;
constexpr int      MAX_RECORDS   = 3000;  // 50 hours
constexpr int      WAVE_LEN      = 200;

// ── State ───────────────────────────────────────────────────────────────────
struct Record {
  float voltage;
  float current;
  float power;
  float ampHours;  // total since the start
  float peak;      // highest current in this minute
};

static Record   records[MAX_RECORDS];
static int      recordCount = 0;

static float    voltage = 0, current = 0, power = 0, peak = 0;
static double   ampSeconds = 0;

static float    wave[WAVE_LEN];
static int      waveCount = 0, waveHead = 0;

static double   sumV = 0, sumA = 0, sumW = 0;
static float    minutePeak = 0;
static int      samples = 0;

static INA226 ina(0x40);
static WebServer http(80);
static WebSocketsServer ws(81);

static float ampHours() { return (float)(ampSeconds / 3600.0); }

// ── Measurement ─────────────────────────────────────────────────────────────
static void sample() {
  static uint32_t lastUs = micros();

  voltage = ina.getBusVoltage();
  const float amps = ina.getShuntVoltage() / SHUNT_OHMS;
  current = amps < NOISE_FLOOR_A ? 0 : amps;
  power   = voltage * current;
  peak    = max(peak, current);

  // Real time between samples. Web requests can delay one, and counting a
  // fixed 100 ms would then lose charge.
  const uint32_t nowUs = micros();
  ampSeconds += current * ((nowUs - lastUs) / 1e6);
  lastUs = nowUs;

  wave[waveHead] = current;
  waveHead = (waveHead + 1) % WAVE_LEN;
  if (waveCount < WAVE_LEN) waveCount++;

  sumV += voltage;
  sumA += current;
  sumW += power;
  minutePeak = max(minutePeak, current);
  samples++;
}

static void addRecord() {
  if (samples > 0 && recordCount < MAX_RECORDS) {
    const Record r = {(float)(sumV / samples), (float)(sumA / samples), (float)(sumW / samples), ampHours(), minutePeak};
    records[recordCount++] = r;
    char msg[200];
    snprintf(msg, sizeof(msg),
             "{\"t\":\"hist\",\"min\":%d,\"v\":%.2f,\"a\":%.4f,\"p\":%.2f,\"ah\":%.6f,\"pk\":%.4f}", recordCount,
             r.voltage, r.current, r.power, r.ampHours, r.peak);
    ws.broadcastTXT(msg);
  } else if (recordCount == MAX_RECORDS) {
    Serial.println("[LOG] Full, download the CSV and restart");
  }
  sumV = sumA = sumW = 0;
  minutePeak = 0;
  samples = 0;
}

// ── HTTP ────────────────────────────────────────────────────────────────────
// Collects small strings and sends them in 1 KB chunks.
struct ChunkWriter {
  char buf[1024];
  size_t len = 0;
  void add(const char* s) {
    const size_t n = strlen(s);
    if (len + n >= sizeof(buf)) flush();
    memcpy(buf + len, s, n);
    len += n;
  }
  void flush() {
    if (len > 0) http.sendContent(buf, len);
    len = 0;
  }
};

static void beginChunked(const char* type) {
  http.setContentLength(CONTENT_LENGTH_UNKNOWN);
  http.send(200, type, "");
}

static void handleCsv() {
  http.sendHeader("Content-Disposition", "attachment; filename=\"current_log.csv\"");
  beginChunked("text/csv");
  ChunkWriter w;
  char row[112];
  w.add("Minute,Voltage_V,Avg_Current_A,Power_W,Accumulated_Ah,Peak_Current_A\n");
  for (int i = 0; i < recordCount; i++) {
    const Record& r = records[i];
    snprintf(row, sizeof(row), "%d,%.2f,%.4f,%.2f,%.6f,%.4f\n", i + 1, r.voltage, r.current, r.power, r.ampHours,
             r.peak);
    w.add(row);
  }
  w.flush();
  http.sendContent("");
}

static void handleHistory() {
  beginChunked("application/json");
  ChunkWriter w;
  char row[128];
  w.add("[");
  for (int i = 0; i < recordCount; i++) {
    const Record& r = records[i];
    snprintf(row, sizeof(row), "%s{\"min\":%d,\"v\":%.2f,\"a\":%.4f,\"p\":%.2f,\"ah\":%.6f,\"pk\":%.4f}",
             i ? "," : "", i + 1, r.voltage, r.current, r.power, r.ampHours, r.peak);
    w.add(row);
  }
  w.add("]");
  w.flush();
  http.sendContent("");
}

static void handleWave() {
  beginChunked("application/json");
  ChunkWriter w;
  char item[16];
  w.add("[");
  const int start = waveCount < WAVE_LEN ? 0 : waveHead;  // oldest sample
  for (int i = 0; i < waveCount; i++) {
    snprintf(item, sizeof(item), "%s%.4f", i ? "," : "", wave[(start + i) % WAVE_LEN]);
    w.add(item);
  }
  w.add("]");
  w.flush();
  http.sendContent("");
}

// ── Wi-Fi ───────────────────────────────────────────────────────────────────
static void joinWifi() {
  WiFi.disconnect();
  WiFi.config(LOCAL_IP, GATEWAY, SUBNET, GATEWAY);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

static void onWifiEvent(WiFiEvent_t event) {
  if (event != ARDUINO_EVENT_WIFI_STA_GOT_IP) return;
  Serial.printf("[WIFI] http://%s\n", WiFi.localIP().toString().c_str());
  MDNS.end();
  if (MDNS.begin(MDNS_HOST)) MDNS.addService("http", "tcp", 80);
}

// ── Main ────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!ina.begin()) {
    Serial.println("[INA226] Not found, check the wiring");
    while (true) delay(1000);
  }
  if (ina.setMaxCurrentShunt(MAX_CURRENT_A, SHUNT_OHMS) != INA226_ERR_NONE) {
    Serial.println("[INA226] Calibration rejected, check SHUNT_OHMS and MAX_CURRENT_A");
  }

  // The monitor also runs without Wi-Fi. loop() joins as soon as it can.
  WiFi.onEvent(onWifiEvent);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  joinWifi();

  http.on("/", []() { http.send_P(200, "text/html", WEB_PAGE); });
  http.on("/download", handleCsv);
  http.on("/histjson", handleHistory);
  http.on("/wavejson", handleWave);
  http.begin();

  ws.begin();
  ws.enableHeartbeat(10000, 3000, 2);  // drops browsers that went away
}

void loop() {
  static uint32_t lastSampleMs = 0, lastRecordMs = millis(), lastWifiMs = millis();
  http.handleClient();
  ws.loop();

  const uint32_t now = millis();
  if (WiFi.status() != WL_CONNECTED && now - lastWifiMs >= WIFI_RETRY_MS) {
    lastWifiMs = now;
    joinWifi();
  }
  if (now - lastSampleMs >= SAMPLE_MS) {
    lastSampleMs = now;
    sample();

    const uint32_t s = now / 1000;
    char msg[200];
    snprintf(msg, sizeof(msg),
             "{\"t\":\"live\",\"v\":%.2f,\"i\":%.4f,\"p\":%.2f,\"pk\":%.4f,\"ah\":%.6f,\"rt\":\"%02lu:%02lu:%02lu\"}",
             voltage, current, power, peak, ampHours(), (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60),
             (unsigned long)(s % 60));
    ws.broadcastTXT(msg);
  }
  if (now - lastRecordMs >= RECORD_MS) {
    lastRecordMs = now;
    addRecord();
  }
}
