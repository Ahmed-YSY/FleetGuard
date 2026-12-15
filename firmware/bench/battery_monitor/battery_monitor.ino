// FleetGuard bench tool: battery monitor (ESP32 + MAX17048)
// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Logs the voltage of one Li-ion cell for long discharge tests. The ESP32
// opens its own Wi-Fi network, so it works anywhere. One averaged record is
// written to flash every 5 minutes and survives a reset or power loss.
//
// Wiring     MAX17048 VCC to 3V3, GND to GND, SDA to GPIO21, SCL to GPIO22,
//            battery + to CELL+, battery - to GND
// Dashboard  join AP_SSID, then open http://192.168.4.1
// Library    WebSockets by Markus Sattler

#include <Arduino.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <Wire.h>

#include "web_page.h"

// ── Config ──────────────────────────────────────────────────────────────────
const char* AP_SSID     = "FleetGuard-Battery";
const char* AP_PASSWORD = "change-me";  // at least 8 characters
const char* MDNS_HOST   = "battery";    // http://battery.local

constexpr uint8_t PIN_SDA = 21;
constexpr uint8_t PIN_SCL = 22;

constexpr uint8_t GAUGE_ADDR = 0x36;
constexpr uint8_t REG_VCELL  = 0x02;  // 78.125 uV per step
constexpr uint8_t REG_CRATE  = 0x16;  // 0.208 %/h per step, signed
constexpr float   VOLT_CAL   = 0.060f;  // offset that matched this board to a multimeter

constexpr uint32_t SAMPLE_MS     = 500;
constexpr uint32_t RECORD_MS     = 300000;  // also MPR in web_page.h
constexpr uint32_t CLOCK_SAVE_MS = 10000;
constexpr int      MIN_PER_REC   = RECORD_MS / 60000;
constexpr int      MAX_RECORDS   = 3000;    // about 10 days
constexpr int      WAVE_LEN      = 200;

// ── State ───────────────────────────────────────────────────────────────────
struct Record {  // layout of /hist.bin
  float voltage;
  float percent;
  float rate;    // %/h, negative while discharging
  float lowest;  // lowest percent in this record
};

static Record   records[MAX_RECORDS];
static int      recordCount = 0;
static Record   live = {0, 0, 0, 100};
static bool     sensorOk = false;

static float    wave[WAVE_LEN];
static int      waveCount = 0, waveHead = 0;

static double   sumV = 0, sumP = 0;
static int      samples = 0;
static float    minP = 100;

static uint32_t clockBaseSec = 0;  // run time from before the last restart

static const char* LOG_FILE = "/hist.bin";
static Preferences prefs;
static WebServer http(80);
static WebSocketsServer ws(81);

static uint32_t runSeconds() { return clockBaseSec + millis() / 1000; }

// ── MAX17048 ────────────────────────────────────────────────────────────────
static bool readRegister(uint8_t reg, uint16_t& out) {
  Wire.beginTransmission(GAUGE_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(GAUGE_ADDR, (uint8_t)2) != 2) return false;
  out = (uint16_t)Wire.read() << 8;
  out |= (uint8_t)Wire.read();
  return true;
}

// Charge level from a typical resting Li-ion curve. Under load the voltage
// sags, so this is an estimate.
static float percentFromVoltage(float v) {
  static const float curve[][2] = {{4.20, 100}, {4.10, 90}, {4.00, 80}, {3.92, 70}, {3.86, 60}, {3.81, 50},
                                   {3.78, 40},  {3.76, 30}, {3.73, 20}, {3.69, 10}, {3.50, 5},  {3.30, 0}};
  constexpr int n = sizeof(curve) / sizeof(curve[0]);
  if (v >= curve[0][0]) return 100;
  for (int i = 1; i < n; i++) {
    if (v < curve[i][0]) continue;
    const float r = (v - curve[i][0]) / (curve[i - 1][0] - curve[i][0]);
    return curve[i][1] + r * (curve[i - 1][1] - curve[i][1]);
  }
  return 0;
}

static void sampleBattery() {
  uint16_t rawV, rawRate;
  sensorOk = readRegister(REG_VCELL, rawV) && readRegister(REG_CRATE, rawRate);
  if (!sensorOk) return;

  const float v = rawV * 78.125e-6f + VOLT_CAL;
  if (v < 2.0f || v > 4.35f) {  // not a Li-ion cell: loose wire or no battery
    sensorOk = false;
    return;
  }
  live.voltage = v;
  live.percent = percentFromVoltage(v);
  live.rate    = (int16_t)rawRate * 0.208f;
  live.lowest  = min(live.lowest, live.percent);

  wave[waveHead] = v;
  waveHead = (waveHead + 1) % WAVE_LEN;
  if (waveCount < WAVE_LEN) waveCount++;

  sumV += v;
  sumP += live.percent;
  minP = min(minP, live.percent);
  samples++;
}

// ── Flash log ───────────────────────────────────────────────────────────────
static void loadLog() {
  File f = LittleFS.open(LOG_FILE, "r");
  Record r;
  while (f && recordCount < MAX_RECORDS && f.read((uint8_t*)&r, sizeof(r)) == sizeof(r)) {
    records[recordCount++] = r;
    live.lowest = min(live.lowest, r.lowest);
  }
  if (f) f.close();
  Serial.printf("[LOG] %d records restored\n", recordCount);
}

static void addRecord() {
  if (samples == 0) return;  // the sensor was offline the whole time
  if (recordCount == MAX_RECORDS) {
    Serial.println("[LOG] Full, record dropped");
    return;
  }
  const Record r = {(float)(sumV / samples), (float)(sumP / samples), live.rate, minP};
  records[recordCount++] = r;

  File f = LittleFS.open(LOG_FILE, "a");
  if (f) {
    f.write((const uint8_t*)&r, sizeof(r));
    f.close();
  }
  char msg[160];
  snprintf(msg, sizeof(msg), "{\"t\":\"hist\",\"min\":%d,\"v\":%.3f,\"p\":%.1f,\"cr\":%.2f,\"lo\":%.1f}",
           recordCount * MIN_PER_REC, r.voltage, r.percent, r.rate, r.lowest);
  ws.broadcastTXT(msg);
}

static void resetInterval() {
  sumV = sumP = 0;
  samples = 0;
  minP = 100;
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
  http.sendHeader("Content-Disposition", "attachment; filename=\"battery_log.csv\"");
  beginChunked("text/csv");
  ChunkWriter w;
  char row[96];
  w.add("Minute,Voltage_V,Charge_pct,Rate_pct_per_hr,Low_pct\n");
  for (int i = 0; i < recordCount; i++) {
    const Record& r = records[i];
    snprintf(row, sizeof(row), "%d,%.3f,%.1f,%.2f,%.1f\n", (i + 1) * MIN_PER_REC, r.voltage, r.percent, r.rate,
             r.lowest);
    w.add(row);
  }
  w.flush();
  http.sendContent("");
}

static void handleHistory() {
  beginChunked("application/json");
  ChunkWriter w;
  char row[112];
  w.add("[");
  for (int i = 0; i < recordCount; i++) {
    const Record& r = records[i];
    snprintf(row, sizeof(row), "%s{\"min\":%d,\"v\":%.3f,\"p\":%.1f,\"cr\":%.2f,\"lo\":%.1f}", i ? "," : "",
             (i + 1) * MIN_PER_REC, r.voltage, r.percent, r.rate, r.lowest);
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
    snprintf(item, sizeof(item), "%s%.3f", i ? "," : "", wave[(start + i) % WAVE_LEN]);
    w.add(item);
  }
  w.add("]");
  w.flush();
  http.sendContent("");
}

static void handleClear() {
  LittleFS.remove(LOG_FILE);
  recordCount = 0;
  live.lowest = 100;
  resetInterval();
  clockBaseSec = 0 - millis() / 1000;  // run time restarts at zero
  http.send(200, "text/plain", "cleared");
}

// ── Main ────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);

  if (LittleFS.begin(true)) loadLog();
  else Serial.println("[LOG] LittleFS failed, records will not survive a reset");

  prefs.begin("battmon", false);
  clockBaseSec = prefs.getUInt("run_s", 0);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  WiFi.setSleep(false);
  if (MDNS.begin(MDNS_HOST)) MDNS.addService("http", "tcp", 80);
  Serial.printf("[WIFI] Join \"%s\" and open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  http.on("/", []() { http.send_P(200, "text/html", WEB_PAGE); });
  http.on("/download", handleCsv);
  http.on("/histjson", handleHistory);
  http.on("/wavejson", handleWave);
  http.on("/clear", HTTP_POST, handleClear);
  http.begin();

  ws.begin();
  ws.enableHeartbeat(10000, 3000, 2);  // drops browsers that went away
}

void loop() {
  static uint32_t lastSampleMs = 0, lastRecordMs = millis(), lastClockMs = 0;
  http.handleClient();
  ws.loop();

  const uint32_t now = millis();
  if (now - lastSampleMs >= SAMPLE_MS) {
    lastSampleMs = now;
    sampleBattery();

    const uint32_t s = runSeconds();
    char msg[200];
    snprintf(msg, sizeof(msg),
             "{\"t\":\"live\",\"ok\":%d,\"v\":%.3f,\"p\":%.1f,\"cr\":%.2f,\"lo\":%.1f,\"rt\":\"%02lu:%02lu:%02lu\"}",
             sensorOk ? 1 : 0, live.voltage, live.percent, live.rate, live.lowest, (unsigned long)(s / 3600),
             (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
    ws.broadcastTXT(msg);
  }
  if (now - lastClockMs >= CLOCK_SAVE_MS) {
    lastClockMs = now;
    prefs.putUInt("run_s", runSeconds());
  }
  if (now - lastRecordMs >= RECORD_MS) {
    lastRecordMs = now;
    addRecord();
    resetInterval();
  }
}
