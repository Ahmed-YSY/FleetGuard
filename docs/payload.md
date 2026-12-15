# MQTT messages

The tracker publishes JSON to one topic, `fleetguard/device01/telemetry` by default.

## Fields in every message

| Field | Meaning |
| --- | --- |
| `seq` | Message counter since the last start |
| `ts_ms` | Milliseconds since the last start |
| `utc` | Time of the event, available after the first GPS fix |
| `device_id` | Name of the tracker |
| `event` | See the next table |
| `s1`, `s2` | Device case, fuel cap: 1 closed, 0 open |
| `mag1`, `mag2` | Cargo door 1 and 2: 1 closed, 0 open |
| `loc` | 1 with a live GPS fix, 0 with the last known position |
| `lat`, `lng` | Position |
| `type` | `live`, `alarm` (OBD-II limit or fuel theft), or `buffered` (stored while offline, sent later) |

## Events

| `event` | Sent when | Extra fields |
| --- | --- | --- |
| `telemetry` | every 30 s, and when a sensor closes again | GPS details, `obd` if the values are fresh |
| `obd2` | an OBD-II frame arrives | GPS details, `obd`, `alarms` |
| `sensor_alert` | a sensor opens | GPS details |
| `alarm` | an OBD-II limit is passed | `obd`, `alarms` |
| `fuel_theft` | a fuel check fails | `reason`, `fuel_sensor` |
| `power_save_enter` | the tracker goes to sleep | `uptime_s`, `signal_dbm`, all alarms `false` |

GPS details are `gps_fix`, `gps_has_fix`, `gps_has_stored`, `gps_age_ms`, `gps_speed` (km/h) and
`alt` (m).

## Example

```json
{
  "seq": 42,
  "ts_ms": 1261034,
  "device_id": "fleetguard-01",
  "event": "obd2",
  "utc": "2026-01-01T08:15:30Z",
  "s1": 1, "s2": 1, "mag1": 1, "mag2": 1,
  "loc": 1, "lat": -6.175400, "lng": 106.827200,
  "gps_fix": true, "gps_has_fix": true, "gps_has_stored": false,
  "gps_age_ms": 800, "gps_speed": 42.6, "alt": 12,
  "theft_detected": false,
  "obd": {
    "speed": 42, "rpm": 2300, "throttle": 18, "coolant_temp": 88,
    "engine_load": 34, "fuel_level": 71.5, "fuel_theft": false
  },
  "alarms": {
    "speed": false, "rpm": false, "coolant": false,
    "engine_load": false, "throttle": false, "fuel_theft": false
  },
  "type": "live"
}
```

A fuel theft carries the levels before and after:

```json
{
  "event": "fuel_theft",
  "reason": "sensor_drop",
  "fuel_sensor": { "pct": 58, "from_pct": 71, "drop_pct": 13, "liters": 116, "stolen_l": 26 }
}
```

`reason` is `sensor_drop` (probe) or `cap_no_refuel` (cap opened, level did not rise).
