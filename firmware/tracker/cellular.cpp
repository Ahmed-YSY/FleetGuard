// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#define TINY_GSM_MODEM_SIM7600
#define TINY_GSM_RX_BUFFER 1024

#include "cellular.h"

#include <Preferences.h>
#include <PubSubClient.h>
#include <TinyGsmClient.h>
#include <sys/time.h>
#include <time.h>

#include "config.h"

static HardwareSerial modemSerial(1);
static TinyGsm        modem(modemSerial);
static TinyGsmClient  tcp(modem);
static PubSubClient   mqtt(tcp);
static Preferences    prefs;

static SemaphoreHandle_t modemLock = nullptr;
static portMUX_TYPE gpsMux = portMUX_INITIALIZER_UNLOCKED;

static volatile bool    modemUp = false;
static volatile bool    dataUp  = false;
static volatile bool    mqttUp  = false;
static volatile uint8_t csq     = 99;  // 0..31, 99 = no signal

struct GpsState {
  bool     live, hadFix, restored;
  double   lat, lng;
  float    speedKmh, altM;
  uint32_t fixMs;
};
static GpsState gps = {};

static bool lock(uint32_t ms) { return xSemaphoreTake(modemLock, pdMS_TO_TICKS(ms)) == pdTRUE; }
static void unlock() { xSemaphoreGive(modemLock); }

static void linkDown() {
  dataUp = false;
  mqttUp = false;
}

bool cellularOnline() { return modemUp && dataUp; }
bool modemReady() { return modemUp; }
bool mqttConnected() { return cellularOnline() && mqttUp; }
int  signalDbm() { return csq == 99 ? 0 : -113 + 2 * (int)csq; }

// ── GNSS ────────────────────────────────────────────────────────────────────

GpsFix gpsSnapshot() {
  portENTER_CRITICAL(&gpsMux);
  const GpsState g = gps;
  portEXIT_CRITICAL(&gpsMux);
  return {g.live, g.hadFix, g.restored, g.lat, g.lng, g.speedKmh, g.altM, g.hadFix ? millis() - g.fixMs : 0};
}

static void gpsRestore() {
  prefs.begin("fleetguard", true);
  const double lat = prefs.getDouble("lat", 0);
  const double lng = prefs.getDouble("lng", 0);
  const float  alt = prefs.getFloat("alt", 0);
  prefs.end();
  if ((lat == 0 && lng == 0) || fabs(lat) > 90 || fabs(lng) > 180) return;

  portENTER_CRITICAL(&gpsMux);
  gps.lat      = lat;
  gps.lng      = lng;
  gps.altM     = alt;
  gps.restored = true;
  portEXIT_CRITICAL(&gpsMux);
  Serial.println("[GPS] Last position restored from flash");
}

void gpsSaveNow() {
  const GpsFix f = gpsSnapshot();
  if (!f.hadFix) return;
  prefs.begin("fleetguard", false);
  prefs.putDouble("lat", f.lat);
  prefs.putDouble("lng", f.lng);
  prefs.putFloat("alt", f.altM);
  prefs.end();
}

// "0613.4775","S" (DDMM.mmmm) to decimal degrees.
static double nmeaToDegrees(const char* value, const char* dir) {
  const double v   = atof(value);
  const int    deg = (int)(v / 100);
  const double out = deg + (v - deg * 100.0) / 60.0;
  return (dir[0] == 'S' || dir[0] == 'W') ? -out : out;
}

// Days since 1970-01-01, Howard Hinnant's days_from_civil.
static int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int      era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

static int twoDigits(const char* s) { return (s[0] - '0') * 10 + (s[1] - '0'); }

// date = DDMMYY, time = HHMMSS.s, both UTC.
static void setClock(const char* date, const char* time) {
  static bool done = false;  // once per boot, so the clock never jumps while running
  if (done || strlen(date) != 6 || strlen(time) < 6) return;
  const int64_t days = daysFromCivil(2000 + twoDigits(date + 4), twoDigits(date + 2), twoDigits(date));
  const struct timeval tv = {
      (time_t)(days * 86400 + twoDigits(time) * 3600 + twoDigits(time + 2) * 60 + twoDigits(time + 4)), 0};
  settimeofday(&tv, nullptr);
  done = true;
}

// Caller holds the lock. Returns false when the modem gave no answer.
static bool gpsPoll() {
  while (modem.stream.available()) modem.stream.read();
  modem.sendAT("+CGPSINFO");
  delay(20);
  if (modem.waitResponse(800L, "+CGPSINFO:") != 1) {
    modem.waitResponse(50L);
    return false;
  }
  char buf[128];
  const size_t len = modem.stream.readBytesUntil('\n', buf, sizeof(buf) - 1);
  buf[len] = '\0';
  modem.waitResponse(50L);

  // lat, N/S, lng, E/W, date, UTC time, altitude, speed (knots), course
  char* field[9] = {};
  int   count = 0;
  for (char* p = buf; p && count < 9; count++) {
    while (*p == ' ') p++;
    field[count] = p;
    p = strchr(p, ',');
    if (p) *p++ = '\0';
  }

  if (count < 8 || field[0][0] == '\0' || field[2][0] == '\0') {  // no fix yet
    portENTER_CRITICAL(&gpsMux);
    gps.live = false;
    portEXIT_CRITICAL(&gpsMux);
    return true;
  }

  const double lat   = nmeaToDegrees(field[0], field[1]);
  const double lng   = nmeaToDegrees(field[2], field[3]);
  const float  alt   = atof(field[6]);
  const float  speed = atof(field[7]) * 1.852f;

  portENTER_CRITICAL(&gpsMux);
  gps.live     = true;
  gps.hadFix   = true;
  gps.lat      = lat;
  gps.lng      = lng;
  gps.altM     = alt;
  gps.speedKmh = speed;
  gps.fixMs    = millis();
  portEXIT_CRITICAL(&gpsMux);

  setClock(field[4], field[5]);
  return true;
}

// Some modem firmware switches GNSS off after an AT error.
static void gpsEnsureOn() {
  modem.sendAT("+CGPS?");
  if (modem.waitResponse(1500L, "+CGPS:") != 1) return;
  const int on = modem.stream.parseInt();
  modem.waitResponse(500L);
  if (on != 1) {
    modem.sendAT("+CGPS=1,1");
    modem.waitResponse(2000L);
  }
}

// ── Modem ───────────────────────────────────────────────────────────────────

static void modemPowerKey() {
  pinMode(PIN_MODEM_PWRKEY, OUTPUT);
  digitalWrite(PIN_MODEM_PWRKEY, HIGH);
  delay(100);
  digitalWrite(PIN_MODEM_PWRKEY, LOW);
  delay(1500);
  digitalWrite(PIN_MODEM_PWRKEY, HIGH);
  delay(15000);  // boot time
}

// Works from any state: off, asleep or already running. Caller holds the lock.
static bool modemInit() {
  modemSerial.begin(115200, SERIAL_8N1, PIN_MODEM_RX, PIN_MODEM_TX);
  delay(1000);

  bool awake = false;
  for (int i = 0; i < 20 && !awake; i++) {
    modemSerial.println("AT");  // the first bytes only wake a sleeping UART
    delay(100);
    awake = modem.testAT(500);
    if (!awake) delay(400);
  }
  if (!awake) modemPowerKey();

  const uint32_t start = millis();
  while (modemSerial.available() && millis() - start < 1000) {
    modemSerial.read();
    delay(1);
  }

  modemSerial.println("ATE0");
  delay(150);
  if (!modem.init()) return false;

  modem.sendAT("+CSCLK=0");  // UART sleep off
  modem.waitResponse(500L);
  modem.sendAT("+CFUN=1");   // radio on, it may still be in flight mode
  modem.waitResponse(10000L);
  delay(550);
  modem.setNetworkMode(38);  // LTE only
  delay(50);
  modem.sendAT("+CGPSAUTO=1");
  modem.waitResponse(1000L);
  modem.sendAT("+CGPS=1,1");
  modem.waitResponse(2000L);
  return true;
}

static uint32_t lastGpsMs, lastSaveMs, lastModemCheckMs, lastLinkCheckMs, lastGprsMs, lastMqttMs;

static void serviceModem() {
  if (!modemUp) {
    if (!lock(5000)) return;
    modemUp = modemInit();
    unlock();
    if (modemUp) lastGpsMs = millis() - GPS_POLL_MS;
    return;
  }
  if (millis() - lastModemCheckMs < MODEM_CHECK_MS || !lock(2000)) return;
  lastModemCheckMs = millis();
  if (!modem.testAT(1000)) {
    Serial.println("[MODEM] No answer, power cycling");
    linkDown();
    modemPowerKey();
    modemUp = modemInit();
  }
  unlock();
}

static void serviceGps() {
  if (!modemUp || millis() - lastGpsMs < GPS_POLL_MS || !lock(2000)) return;
  lastGpsMs = millis();
  const bool answered = gpsPoll();
  if (!answered) gpsEnsureOn();
  unlock();
  if (answered && millis() - lastSaveMs >= GPS_SAVE_MS) {
    lastSaveMs = millis();
    gpsSaveNow();
  }
}

static void serviceDataLink() {
  if (!modemUp) {
    linkDown();
    return;
  }
  if (millis() - lastLinkCheckMs < LINK_CHECK_MS || !lock(2000)) return;
  lastLinkCheckMs = millis();

  // CSQ drops to 99 within seconds of losing the antenna. The registration
  // status is cached by the modem and can lag by 30 s or more.
  const int q = modem.getSignalQuality();
  csq = (q < 0 || q > 31) ? 99 : (uint8_t)q;

  if (csq == 99) {
    linkDown();
    if (mqtt.connected()) mqtt.disconnect();
  } else if (!modem.isNetworkConnected()) {
    dataUp = false;
    if (millis() - lastGprsMs > GPRS_RECONNECT_MS) {
      lastGprsMs = millis();
      modem.waitForNetwork(3000);
    }
  } else {
    dataUp = modem.isGprsConnected();
    if (!dataUp && millis() - lastGprsMs > GPRS_RECONNECT_MS) {
      lastGprsMs = millis();
      dataUp = modem.gprsConnect(CELL_APN, CELL_USER, CELL_PASS);
    }
  }
  unlock();
}

static void serviceMqtt() {
  if (!cellularOnline() || !lock(50)) return;
  mqtt.loop();
  mqttUp = mqtt.connected();
  if (!mqttUp && millis() - lastMqttMs > MQTT_RECONNECT_MS) {
    lastMqttMs = millis();
    char id[32];
    snprintf(id, sizeof(id), "%s-%06lx", DEVICE_ID, (unsigned long)(ESP.getEfuseMac() >> 24) & 0xFFFFFF);
    mqttUp = strlen(MQTT_USER) > 0 ? mqtt.connect(id, MQTT_USER, MQTT_PASS) : mqtt.connect(id);
    Serial.printf("[MQTT] %s\n", mqttUp ? "Connected" : "Connection failed");
  }
  unlock();
}

void cellularBegin() {
  modemLock = xSemaphoreCreateMutex();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(2048);
  gpsRestore();
}

void cellularService() {
  serviceModem();
  serviceGps();
  serviceDataLink();
  serviceMqtt();
}

bool mqttPublish(const char* json, const char* type, uint32_t waitMs) {
  if (!cellularOnline()) return false;

  String payload(json);
  if (type && payload.endsWith("}")) {
    payload.remove(payload.length() - 1);
    payload += ",\"type\":\"";
    payload += type;
    payload += "\"}";
  }

  if (!lock(waitMs)) return false;
  mqtt.loop();
  mqttUp = mqtt.connected();
  const bool ok = mqttUp && mqtt.publish(MQTT_TOPIC, payload.c_str());
  unlock();
  return ok;
}

void cellularShutdown(ModemSleep mode) {
  lock(20000);  // never released: the chip sleeps next
  if (mqtt.connected()) mqtt.disconnect();
  linkDown();
  if (!modemUp) return;
  modem.gprsDisconnect();

  if (mode == ModemSleep::PowerOff) {
    modem.poweroff();
    return;
  }
  if (mode == ModemSleep::RadioOff) {
    modem.sendAT("+CFUN=4");  // radio off, GNSS keeps its satellite data
    modem.waitResponse(5000L);
    delay(300);
  }
  modem.sendAT("+CSCLK=2");
  modem.waitResponse();
}
