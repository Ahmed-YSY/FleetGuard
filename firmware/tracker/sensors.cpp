// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#include "sensors.h"

#include <driver/gpio.h>
#include <esp_sleep.h>
#if CONFIG_IDF_TARGET_ESP32
#include <driver/rtc_io.h>
#endif

#include "config.h"
#include "fuel.h"

static const uint8_t SENSOR_PINS[] = {PIN_CASE, PIN_FUEL_CAP, PIN_DOOR1, PIN_DOOR2};

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static SensorState current = {1, 1, 1, 1};
static TaskHandle_t taskHandle = nullptr;

static bool wakeChange = false;
static SensorState wakeState;

// Survives deep sleep.
RTC_DATA_ATTR static bool rtcValid = false;
RTC_DATA_ATTR static SensorState rtcState = {1, 1, 1, 1};
RTC_DATA_ATTR static float rtcFuelPct = -1.0f;

// The limit switches pull the pin LOW when the housing or cap is opened.
// The reed switches pull it LOW while the door is closed, so they are inverted.
SensorState sensorsRead() {
  return {
      (uint8_t)(digitalRead(PIN_CASE) == HIGH),
      (uint8_t)(digitalRead(PIN_FUEL_CAP) == HIGH),
      (uint8_t)(digitalRead(PIN_DOOR1) == LOW),
      (uint8_t)(digitalRead(PIN_DOOR2) == LOW),
  };
}

SensorState sensorsCurrent() {
  portENTER_CRITICAL(&mux);
  SensorState s = current;
  portEXIT_CRITICAL(&mux);
  return s;
}

static void setCurrent(const SensorState& s) {
  portENTER_CRITICAL(&mux);
  current = s;
  portEXIT_CRITICAL(&mux);
}

static void IRAM_ATTR onPinChange() {
  BaseType_t woken = pdFALSE;
  if (taskHandle) vTaskNotifyGiveFromISR(taskHandle, &woken);
  if (woken) portYIELD_FROM_ISR();
}

static void printState(const SensorState& s) {
  Serial.println("[SENSOR] State changed");
  Serial.printf("  Device case  : %s\n", s.casing ? "sealed" : "OPEN");
  Serial.printf("  Fuel cap     : %s\n", s.fuelCap ? "closed" : "OPEN");
  Serial.printf("  Cargo door 1 : %s\n", s.door1 ? "closed" : "OPEN");
  Serial.printf("  Cargo door 2 : %s\n", s.door2 ? "closed" : "OPEN");
}

// Sleeps until a pin interrupt, debounces, then reports a real change.
static void sensorTask(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_MS));
    while (ulTaskNotifyTake(pdTRUE, 0) > 0) vTaskDelay(pdMS_TO_TICKS(5));

    const SensorState before = sensorsCurrent();
    const SensorState now    = sensorsRead();
    if (now == before) continue;

    setCurrent(now);
    postEvent(EventKind::SensorChange, now);
    printState(now);
    if (before.fuelCap && !now.fuelCap) fuelCapOpened(fuelBestLevel());
  }
}

// Pins that ended the last deep sleep, as a GPIO bit mask.
static uint64_t wakePinMask() {
  switch (esp_sleep_get_wakeup_cause()) {
#if CONFIG_IDF_TARGET_ESP32
    case ESP_SLEEP_WAKEUP_EXT0: return 1ULL << PIN_FUEL_CAP;
    case ESP_SLEEP_WAKEUP_EXT1: return esp_sleep_get_ext1_wakeup_status();
#else
    case ESP_SLEEP_WAKEUP_GPIO: return esp_sleep_get_gpio_wakeup_status();
#endif
    default: return 0;
  }
}

void sensorsBegin() {
  const uint64_t woke = wakePinMask();

  // Release whatever deep sleep did to the pins.
#if CONFIG_IDF_TARGET_ESP32
  rtc_gpio_deinit((gpio_num_t)PIN_FUEL_CAP);
  rtc_gpio_deinit((gpio_num_t)PIN_DOOR1);
#endif
  for (uint8_t pin : SENSOR_PINS) {
    gpio_hold_dis((gpio_num_t)pin);
    pinMode(pin, INPUT_PULLUP);
  }
  delay(DEBOUNCE_MS);

  const SensorState now = sensorsRead();
  setCurrent(now);

  if (esp_reset_reason() == ESP_RST_DEEPSLEEP && rtcValid) {
    // A pin that woke the chip did change, even if it has gone back since.
    wakeState = now;
    if ((woke & (1ULL << PIN_CASE)) && rtcState.casing) wakeState.casing = 0;
    if ((woke & (1ULL << PIN_FUEL_CAP)) && rtcState.fuelCap) wakeState.fuelCap = 0;
    if ((woke & (1ULL << PIN_DOOR1)) && rtcState.door1) wakeState.door1 = 0;

    wakeChange = (wakeState != rtcState);
    if (wakeChange) {
      Serial.println("[SENSOR] Changed during sleep:");
      printState(wakeState);
      if (rtcState.fuelCap && !wakeState.fuelCap) fuelCapOpened(rtcFuelPct);
    }
  }
  rtcValid = false;
}

void sensorsStart() {
  xTaskCreate(sensorTask, "sensors", 4096, nullptr, 4, &taskHandle);
  for (uint8_t pin : SENSOR_PINS) attachInterrupt(digitalPinToInterrupt(pin), onPinChange, CHANGE);
  xTaskNotifyGive(taskHandle);  // catches a change from before the interrupts were on
}

bool sensorsTakeWakeChange(SensorState& out) {
  if (!wakeChange) return false;
  wakeChange = false;
  out = wakeState;
  return true;
}

// ── Wake-up pins ────────────────────────────────────────────────────────────
// Each pin is armed for the level it does not have now, otherwise the chip
// would wake again at once.

#if CONFIG_IDF_TARGET_ESP32C3
static void armWakePins() {
  for (uint8_t pin : SENSOR_PINS) {
    const gpio_num_t gpio = (gpio_num_t)pin;
    if (!esp_sleep_is_valid_wakeup_gpio(gpio)) {
      Serial.printf("[POWER] GPIO %u cannot wake the chip, checked at the next wake-up\n", pin);
      continue;
    }
    const bool high = digitalRead(pin);
    // For wake on HIGH, ESP-IDF swaps the pull-up for a pull-down just before
    // sleep. A reed switch that opens would then never read HIGH. Holding the
    // pad first keeps the pull-up in place.
    gpio_hold_en(gpio);
    esp_deep_sleep_enable_gpio_wakeup(1ULL << pin, high ? ESP_GPIO_WAKEUP_GPIO_LOW : ESP_GPIO_WAKEUP_GPIO_HIGH);
  }
}
#else
// The classic ESP32 has one single-pin source (EXT0) and one group source
// (EXT1) with one level for the whole group. The fuel cap gets EXT0 and cargo
// door 1 gets EXT1. The housing switch and door 2 are checked at each wake-up.
static void armWakePins() {
  const gpio_num_t cap  = (gpio_num_t)PIN_FUEL_CAP;
  const gpio_num_t door = (gpio_num_t)PIN_DOOR1;
  const bool capHigh  = digitalRead(PIN_FUEL_CAP);
  const bool doorHigh = digitalRead(PIN_DOOR1);

  for (gpio_num_t pin : {cap, door}) {
    rtc_gpio_init(pin);
    rtc_gpio_set_direction(pin, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(pin);
    rtc_gpio_pullup_en(pin);
  }
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);  // keeps the pull-ups on
  esp_sleep_enable_ext0_wakeup(cap, capHigh ? 0 : 1);
  esp_sleep_enable_ext1_wakeup_io(1ULL << PIN_DOOR1, doorHigh ? ESP_EXT1_WAKEUP_ALL_LOW : ESP_EXT1_WAKEUP_ANY_HIGH);
}
#endif

void sensorsPrepareSleep() {
  for (uint8_t pin : SENSOR_PINS) detachInterrupt(digitalPinToInterrupt(pin));

  // The last state that was reported, not the pins right now: a change in the
  // last few seconds then still shows up as a change at the next boot.
  rtcState   = sensorsCurrent();
  rtcFuelPct = fuelBestLevel();
  rtcValid   = true;
  armWakePins();
}
