// FleetGuard bench tool: fuel level monitor (ESP32 + analog probe)
// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Used to calibrate the fuel probe and tune the theft detection before both
// went into the tracker. On the bench a water-level sensor stands in for the
// fuel probe. Only the calibration table changes for a real tank.
//
// Wiring     probe signal to GPIO34, + to 3V3, - to GND
// Dashboard  join AP_SSID, then open http://192.168.4.1

#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>

#include "web_page.h"

// ── Config ──────────────────────────────────────────────────────────────────
const char* AP_SSID     = "FleetGuard-Fuel";
const char* AP_PASSWORD = "change-me";  // at least 8 characters

constexpr uint8_t PIN_PROBE = 34;  // ADC1, input only

// Measured ADC value and the fill level at that point, lowest first. The probe
// is far from linear, so one empty/full pair is not enough.
struct CalPoint {
  int   adc;
  float pct;
};
constexpr CalPoint CAL[] = {{0, 0}, {1500, 10}, {2050, 25}, {2150, 50}, {2250, 75}, {2350, 100}};
constexpr int CAL_N = sizeof(CAL) / sizeof(CAL[0]);

constexpr float TANK_CAPACITY_L = 200.0f;
constexpr float THEFT_DROP_PCT  = 2.0f;    // below the baseline
constexpr float REFUEL_RISE_PCT = 2.0f;    // above the baseline
constexpr float BASELINE_DRIFT  = 0.002f;  // per sample, lets the baseline follow normal use
constexpr float DEADBAND_PCT    = 1.0f;
constexpr float LOW_FUEL_PCT    = 15.0f;

constexpr uint32_t SAMPLE_MS     = 50;
constexpr uint32_t PRINT_MS      = 1000;
constexpr uint32_t HISTORY_MS    = 2000;
constexpr uint32_t ALERT_HOLD_MS = 10000;

constexpr int MEDIAN_N  = 5;
constexpr int AVERAGE_N = 30;
constexpr int HISTORY_N = 60;
constexpr int EVENTS_N  = 10;

// ── State ───────────────────────────────────────────────────────────────────
static int   rawAdc = 0;
static float fuelPct = 0, baselinePct = 0;
static bool  baselineSet = false, lowFuel = false;

static const char* alert = nullptr;  // "THEFT_ALERT", "REFUELING" or none
static uint32_t alertMs = 0;

static float stolenL = 0;
static int   theftCount = 0, refuelCount = 0;

static int  medianBuf[MEDIAN_N], medianIdx = 0, medianCount = 0;
static int  avgBuf[AVERAGE_N], avgIdx = 0, avgCount = 0;
static long avgSum = 0;

static float history[HISTORY_N];
static int   historyIdx = 0, historyCount = 0;

struct LogEntry {
  uint32_t    ms;
  const char* type;
  String      text;
};
static LogEntry entries[EVENTS_N];
static int entryHead = 0, entryCount = 0;

static WebServer http(80);

static float litres(float pct) { return pct / 100.0f * TANK_CAPACITY_L; }

static void addEvent(const char* type, const String& text) {
  entries[entryHead] = {millis(), type, text};
  entryHead = (entryHead + 1) % EVENTS_N;
  if (entryCount < EVENTS_N) entryCount++;
}

// ── Filtering ───────────────────────────────────────────────────────────────
static int medianFilter(int v) {
  medianBuf[medianIdx] = v;
  medianIdx = (medianIdx + 1) % MEDIAN_N;
  if (medianCount < MEDIAN_N) medianCount++;

  int sorted[MEDIAN_N];
  for (int i = 0; i < medianCount; i++) {
    int j = i;
    for (; j > 0 && sorted[j - 1] > medianBuf[i]; j--) sorted[j] = sorted[j - 1];
    sorted[j] = medianBuf[i];
  }
  return sorted[medianCount / 2];
}

static float movingAverage(int v) {
  if (avgCount == AVERAGE_N) avgSum -= avgBuf[avgIdx];
  else avgCount++;
  avgBuf[avgIdx] = v;
  avgSum += v;
  avgIdx = (avgIdx + 1) % AVERAGE_N;
  return (float)avgSum / avgCount;
}

static float adcToPercent(float adc) {
  if (adc <= CAL[0].adc) return CAL[0].pct;
  for (int i = 1; i < CAL_N; i++) {
    if (adc > CAL[i].adc) continue;
    const float r = (adc - CAL[i - 1].adc) / (float)(CAL[i].adc - CAL[i - 1].adc);
    return CAL[i - 1].pct + r * (CAL[i].pct - CAL[i - 1].pct);
  }
  return CAL[CAL_N - 1].pct;
}

// ── Detection ───────────────────────────────────────────────────────────────
static void setAlert(const char* name) {
  alert   = name;
  alertMs = millis();
}

static void sample() {
  rawAdc = analogRead(PIN_PROBE);
  const float pct = adcToPercent(movingAverage(medianFilter(rawAdc)));

  if (!baselineSet) {
    // Wait for a full filter window, otherwise the first noisy samples would
    // set the reference level.
    if (avgCount < AVERAGE_N) return;
    fuelPct = baselinePct = pct;
    baselineSet = true;
    addEvent("INFO", "Baseline set at " + String(pct, 1) + " %");
    return;
  }
  if (fabsf(pct - fuelPct) >= DEADBAND_PCT) fuelPct = pct;

  const float delta = fuelPct - baselinePct;
  if (delta <= -THEFT_DROP_PCT) {
    stolenL += litres(-delta);
    theftCount++;
    addEvent("THEFT", "Level fell " + String(-delta, 1) + " % (" + String(litres(-delta), 1) + " L)");
    setAlert("THEFT_ALERT");
    baselinePct = fuelPct;
  } else if (delta >= REFUEL_RISE_PCT) {
    refuelCount++;
    addEvent("REFUEL", "Level rose " + String(delta, 1) + " % (" + String(litres(delta), 1) + " L)");
    setAlert("REFUELING");
    baselinePct = fuelPct;
  } else {
    baselinePct += (fuelPct - baselinePct) * BASELINE_DRIFT;
  }
  if (alert && millis() - alertMs > ALERT_HOLD_MS) alert = nullptr;

  const bool low = fuelPct < LOW_FUEL_PCT;
  if (low && !lowFuel) addEvent("LOW_FUEL", "Level below 15 % (" + String(fuelPct, 1) + " %)");
  lowFuel = low;
}

static const char* statusName() { return alert ? alert : lowFuel ? "LOW_FUEL" : "NORMAL"; }

static void clearAll() {
  theftCount = refuelCount = 0;
  stolenL = 0;
  entryHead = entryCount = 0;
  historyIdx = historyCount = 0;
  medianIdx = medianCount = 0;
  avgIdx = avgCount = 0;
  avgSum = 0;
  baselineSet = lowFuel = false;
  alert = nullptr;
  addEvent("INFO", "Data cleared");
}

// ── HTTP ────────────────────────────────────────────────────────────────────
static String buildJson() {
  String j;
  j.reserve(1600);
  j += "{\"raw\":" + String(rawAdc);
  j += ",\"pct\":" + String(fuelPct, 2);
  j += ",\"liters\":" + String(litres(fuelPct), 2);
  j += ",\"capacity\":" + String(TANK_CAPACITY_L, 0);
  j += ",\"status\":\"" + String(statusName()) + "\"";
  j += ",\"theftCount\":" + String(theftCount);
  j += ",\"stolenL\":" + String(stolenL, 2);
  j += ",\"refuelCount\":" + String(refuelCount);
  j += ",\"uptime\":" + String(millis() / 1000);

  j += ",\"history\":[";  // oldest first
  const int start = historyCount < HISTORY_N ? 0 : historyIdx;
  for (int i = 0; i < historyCount; i++) {
    if (i) j += ",";
    j += String(history[(start + i) % HISTORY_N], 1);
  }
  j += "],\"events\":[";  // newest first, t = seconds ago
  for (int i = 0; i < entryCount; i++) {
    const LogEntry& e = entries[(entryHead - 1 - i + EVENTS_N) % EVENTS_N];
    if (i) j += ",";
    j += "{\"type\":\"" + String(e.type) + "\",\"msg\":\"" + e.text + "\",\"t\":" + String((millis() - e.ms) / 1000) + "}";
  }
  j += "]}";
  return j;
}

// ── Main ────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("[WIFI] Join \"%s\" and open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  http.on("/", []() { http.send_P(200, "text/html", WEB_PAGE); });
  http.on("/data", []() { http.send(200, "application/json", buildJson()); });
  http.on("/clear", HTTP_POST, []() {
    clearAll();
    http.send(200, "text/plain", "cleared");
  });
  http.begin();
}

void loop() {
  static uint32_t lastSampleMs = 0, lastHistoryMs = 0, lastPrintMs = 0;
  http.handleClient();

  const uint32_t now = millis();
  if (now - lastSampleMs >= SAMPLE_MS) {
    lastSampleMs = now;
    sample();
  }
  if (now - lastHistoryMs >= HISTORY_MS && baselineSet) {
    lastHistoryMs = now;
    history[historyIdx] = fuelPct;
    historyIdx = (historyIdx + 1) % HISTORY_N;
    if (historyCount < HISTORY_N) historyCount++;
  }
  if (now - lastPrintMs >= PRINT_MS) {
    lastPrintMs = now;
    Serial.printf("ADC %d, fuel %.1f %%\n", rawAdc, fuelPct);
  }
}
