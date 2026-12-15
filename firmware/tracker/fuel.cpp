// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#include "fuel.h"

#include <math.h>

#include "config.h"
#include "events.h"
#include "obd_link.h"
#include "sensors.h"

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static FuelReading reading = {0.0f, 0, 0.0f, false};

// Check 3 state, protected by mux.
struct CapWatch {
  bool     active;
  uint32_t startMs;
  float    basePct;
};
static CapWatch watch = {false, 0, -1.0f};

FuelReading fuelSnapshot() {
  portENTER_CRITICAL(&mux);
  FuelReading r = reading;
  portEXIT_CRITICAL(&mux);
  return r;
}

bool fuelLiveLevel(float& pct) {
  const FuelReading r = fuelSnapshot();
  if (r.valid) {
    pct = r.pct;
    return true;
  }
  const ObdSnapshot obd = obdSnapshot();
  if (obd.fresh) {
    pct = obd.data.fuel_level;
    return true;
  }
  return false;
}

float fuelBestLevel() {
  float pct;
  if (fuelLiveLevel(pct)) return pct;
  const ObdSnapshot obd = obdSnapshot();
  return obd.received ? obd.data.fuel_level : -1.0f;
}

void fuelCapOpened(float basePct) {
  portENTER_CRITICAL(&mux);
  watch = {true, millis(), basePct};
  portEXIT_CRITICAL(&mux);
  Serial.println("[FUEL] Cap opened, watching 5 minutes for a refuel");
}

bool fuelWatchNeedsPower() {
  float pct;
  portENTER_CRITICAL(&mux);
  const bool active = watch.active;
  portEXIT_CRITICAL(&mux);
  return active && fuelLiveLevel(pct);
}

static void endWatch() {
  portENTER_CRITICAL(&mux);
  watch.active = false;
  portEXIT_CRITICAL(&mux);
}

static void checkCapWatch() {
  portENTER_CRITICAL(&mux);
  CapWatch w = watch;
  portEXIT_CRITICAL(&mux);
  if (!w.active) return;

  float pct;
  const bool live = fuelLiveLevel(pct);

  // No level was known when the cap opened: use the first live one.
  if (w.basePct < 0 && live) {
    portENTER_CRITICAL(&mux);
    watch.basePct = pct;
    portEXIT_CRITICAL(&mux);
    return;
  }
  if (live && pct >= w.basePct + FUEL_REFUEL_RISE_PCT) {
    endWatch();
    Serial.printf("[FUEL] Refuel seen: %.1f %% to %.1f %%\n", w.basePct, pct);
    return;
  }
  if (millis() - w.startMs < FUEL_REFUEL_WINDOW_MS) return;

  endWatch();
  if (!live) {
    // A parked car sends no OBD-II level. Without a live reading we can't tell
    // a refuel from a theft. The cap alert itself was already sent.
    Serial.println("[FUEL] Cap watch ended without a live fuel level");
    return;
  }
  Serial.printf("[FUEL] THEFT: cap opened and no refuel (%.1f %% to %.1f %%)\n", w.basePct, pct);
  postEvent(EventKind::FuelTheft, sensorsCurrent(), {"cap_no_refuel", w.basePct, pct});
}

#if HAS_FUEL_PROBE

// ADC value to fuel level. The probe is far from linear, so this is a table.
// Adjust it to your own probe and tank.
struct CalPoint {
  int   adc;
  float pct;
};
static const CalPoint CAL[] = {{0, 0}, {1500, 10}, {2050, 25}, {2150, 50}, {2250, 75}, {2350, 100}};
static constexpr int CAL_N = sizeof(CAL) / sizeof(CAL[0]);

static float adcToPercent(float adc) {
  if (adc <= CAL[0].adc) return CAL[0].pct;
  for (int i = 1; i < CAL_N; i++) {
    if (adc > CAL[i].adc) continue;
    const float r = (adc - CAL[i - 1].adc) / (float)(CAL[i].adc - CAL[i - 1].adc);
    return CAL[i - 1].pct + r * (CAL[i].pct - CAL[i - 1].pct);
  }
  return CAL[CAL_N - 1].pct;
}

// Median of the last 5 samples, removes single spikes.
static int medianFilter(int v) {
  constexpr int N = 5;
  static int buf[N], idx = 0, count = 0;
  buf[idx] = v;
  idx = (idx + 1) % N;
  if (count < N) count++;

  int sorted[N];
  for (int i = 0; i < count; i++) {
    int j = i;
    for (; j > 0 && sorted[j - 1] > buf[i]; j--) sorted[j] = sorted[j - 1];
    sorted[j] = buf[i];
  }
  return sorted[count / 2];
}

// Mean of the last 30 samples (1.5 s at 20 Hz).
static float movingAverage(int v) {
  constexpr int N = 30;
  static int buf[N], idx = 0, count = 0;
  static long sum = 0;
  if (count == N) sum -= buf[idx];
  else count++;
  buf[idx] = v;
  sum += v;
  idx = (idx + 1) % N;
  return (float)sum / count;
}

// Check 1. Compares the newest 5 samples with the 5 from one second ago.
static void checkProbeDrop(float pct) {
  constexpr int N = FUEL_THEFT_WINDOW_MS / FUEL_SAMPLE_MS;
  constexpr int K = 5;
  static float buf[N];
  static int idx = 0, count = 0;
  static uint32_t lastAlertMs = 0;

  buf[idx] = pct;
  idx = (idx + 1) % N;
  if (count < N) count++;
  if (count < N) return;

  float past = 0, recent = 0;
  for (int i = 0; i < K; i++) {
    past += buf[(idx + i) % N];
    recent += buf[(idx - 1 - i + N) % N];
  }
  past /= K;
  recent /= K;

  if (past - recent < FUEL_THEFT_DROP_PCT) return;
  if (lastAlertMs != 0 && millis() - lastAlertMs < FUEL_THEFT_COOLDOWN_MS) return;
  lastAlertMs = millis();

  Serial.printf("[FUEL] THEFT: probe fell from %.1f %% to %.1f %% in 1 s\n", past, recent);
  postEvent(EventKind::FuelTheft, sensorsCurrent(), {"sensor_drop", past, recent});
}

static void sampleProbe() {
  static float shown = -100.0f;
  const int   raw    = analogRead(PIN_FUEL_PROBE);
  const int   med    = medianFilter(raw);
  const float smooth = movingAverage(med);
  const float pct    = adcToPercent(smooth);
  if (fabsf(pct - shown) >= FUEL_DEADBAND_PCT) shown = pct;  // stops jitter at rest

  portENTER_CRITICAL(&mux);
  reading = {shown, raw, smooth, true};
  portEXIT_CRITICAL(&mux);

  checkProbeDrop(adcToPercent(med));
}

#endif  // HAS_FUEL_PROBE

static void fuelTask(void*) {
  for (;;) {
#if HAS_FUEL_PROBE
    sampleProbe();
#endif
    checkCapWatch();
    vTaskDelay(pdMS_TO_TICKS(FUEL_SAMPLE_MS));
  }
}

void fuelBegin() {
#if HAS_FUEL_PROBE
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);  // full 0 to 3.3 V range
#endif
  xTaskCreate(fuelTask, "fuel", 4096, nullptr, 3, nullptr);
}
