// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0

#include "payloads.h"

#include <ArduinoJson.h>
#include <time.h>

#include <atomic>

#include "cellular.h"
#include "config.h"
#include "fuel.h"
#include "obd_link.h"

static uint32_t nextSeq() {
  static std::atomic<uint32_t> seq{0};
  return ++seq;
}

static float litres(float pct) { return pct / 100.0f * FUEL_TANK_CAPACITY_L; }

static const char* eventName(const Event& ev) {
  switch (ev.kind) {
    case EventKind::ObdFrame:     return "obd2";
    case EventKind::ObdAlarm:     return "alarm";
    case EventKind::FuelTheft:    return "fuel_theft";
    case EventKind::SensorChange: return ev.sensors.anyOpen() ? "sensor_alert" : "telemetry";
    default:                      return "telemetry";
  }
}

static void addHeader(JsonDocument& doc, const char* event, uint32_t tsMs, const SensorState& s) {
  doc["seq"]       = nextSeq();
  doc["ts_ms"]     = tsMs;
  doc["device_id"] = DEVICE_ID;
  doc["event"]     = event;

  // Wall clock, known after the first GPS fix. Gives stored records their
  // original time when they are uploaded later.
  const time_t now = time(nullptr);
  if (now > 1700000000) {
    char utc[24];
    struct tm t;
    gmtime_r(&now, &t);
    strftime(utc, sizeof(utc), "%Y-%m-%dT%H:%M:%SZ", &t);
    doc["utc"] = utc;
  }

  doc["s1"]   = s.casing;
  doc["s2"]   = s.fuelCap;
  doc["mag1"] = s.door1;
  doc["mag2"] = s.door2;
}

static void addGps(JsonDocument& doc, bool full) {
  const GpsFix g = gpsSnapshot();
  doc["loc"] = g.live ? 1 : 0;
  doc["lat"] = serialized(String(g.lat, 6));
  doc["lng"] = serialized(String(g.lng, 6));
  if (!full) return;
  doc["gps_fix"]        = g.live;
  doc["gps_has_fix"]    = g.hadFix;
  doc["gps_has_stored"] = g.restored;
  doc["gps_age_ms"]     = g.ageMs;
  doc["gps_speed"]      = g.speedKmh;
  doc["alt"]            = g.altM;
}

static void addFuelProbe(JsonDocument& doc) {
#if HAS_FUEL_PROBE
  const FuelReading f = fuelSnapshot();
  JsonObject o = doc["fuel_sensor"].to<JsonObject>();
  o["pct"]        = f.pct;
  o["liters"]     = litres(f.pct);
  o["adc"]        = f.adc;
  o["adc_smooth"] = f.adcSmooth;
  o["valid"]      = f.valid;
  o["capacity_l"] = FUEL_TANK_CAPACITY_L;
#else
  (void)doc;
#endif
}

static void addObd(JsonDocument& doc, const ObdPacket& p) {
  JsonObject o = doc["obd"].to<JsonObject>();
  o["speed"]        = p.speed;
  o["rpm"]          = p.rpm;
  o["throttle"]     = p.throttle;
  o["coolant_temp"] = p.coolant_temp;
  o["engine_load"]  = p.engine_load;
  o["fuel_level"]   = p.fuel_level;
  o["fuel_theft"]   = p.fuel_theft;

  JsonObject a = doc["alarms"].to<JsonObject>();
  a["speed"]       = p.alarm_speed;
  a["rpm"]         = p.alarm_rpm;
  a["coolant"]     = p.alarm_coolant;
  a["engine_load"] = p.alarm_engine_load;
  a["throttle"]    = p.alarm_throttle;
  a["fuel_theft"]  = p.alarm_fuel_theft;
}

static void addFuelTheft(JsonDocument& doc, const FuelTheftInfo& f) {
  const float drop = f.fromPct - f.toPct;
  doc["reason"] = f.reason;
  JsonObject o = doc["fuel_sensor"].to<JsonObject>();
  o["pct"]      = f.toPct;
  o["from_pct"] = f.fromPct;
  o["drop_pct"] = drop;
  o["liters"]   = litres(f.toPct);
  o["stolen_l"] = litres(drop);
#if HAS_FUEL_PROBE
  o["adc"]      = fuelSnapshot().adc;
#endif
}

static void write(const JsonDocument& doc, char* out, size_t size) {
  if (doc.overflowed() || measureJson(doc) >= size) Serial.println("[JSON] Payload does not fit");
  serializeJson(doc, out, size);
}

void buildEventJson(const Event& ev, char* out, size_t size) {
  JsonDocument doc;
  addHeader(doc, eventName(ev), ev.tsMs, ev.sensors);

  if (ev.kind == EventKind::FuelTheft) {
    addGps(doc, false);
    addFuelTheft(doc, ev.fuel);
    write(doc, out, size);
    return;
  }

  const ObdSnapshot obd = obdSnapshot();
  if (ev.kind == EventKind::ObdAlarm) {
    addGps(doc, false);
    addFuelProbe(doc);
    addObd(doc, obd.data);
  } else {
    addGps(doc, true);
    doc["theft_detected"] = !ev.sensors.casing || (obd.fresh && obd.data.fuel_theft);
    addFuelProbe(doc);
    if (obd.fresh) addObd(doc, obd.data);  // old values would raise old alarms again
  }
  write(doc, out, size);
}

// Last message before the hourly sleep. It carries all fields of a normal
// record with the alarms cleared, so the dashboard shows a quiet vehicle.
void buildPowerSaveJson(const SensorState& sensors, char* out, size_t size) {
  JsonDocument doc;
  addHeader(doc, "power_save_enter", millis(), sensors);
  addGps(doc, true);
  doc["uptime_s"]       = millis() / 1000;
  doc["signal_dbm"]     = signalDbm();
  doc["theft_detected"] = false;
  doc["alarms_cleared"] = true;
  addFuelProbe(doc);
  JsonObject a = doc["alarms"].to<JsonObject>();
  for (const char* k : {"speed", "rpm", "coolant", "engine_load", "throttle", "fuel_theft"}) a[k] = false;
  write(doc, out, size);
}
