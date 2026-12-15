# Firmware

| Sketch | Board | Purpose |
| --- | --- | --- |
| [tracker](tracker) | ESP32-C3-DevKitM-1 (PCB) or ESP32-WROOM-32 | The device itself |
| [obd_simulator](obd_simulator) | any ESP32 | Sends OBD-II frames typed in the Serial Monitor, to test the tracker without a car |
| [bench/battery_monitor](bench/battery_monitor) | ESP32-WROOM-32 + MAX17048 | Logs cell voltage during discharge tests |
| [bench/current_monitor](bench/current_monitor) | ESP32-WROOM-32 + INA226 | Logs current draw and counts amp-hours |
| [bench/fuel_level_monitor](bench/fuel_level_monitor) | ESP32-WROOM-32 + analog probe | Calibrates the fuel probe |

## Build

Use the Arduino IDE or `arduino-cli` with these versions. CI builds with the same ones.

| Package | Version |
| --- | --- |
| esp32 by Espressif (board package) | 3.3.8 |
| TinyGSM | 0.12.0 |
| PubSubClient | 2.8 |
| ArduinoJson | 7.4.3 |
| WebSockets by Markus Sattler (bench tools) | 2.7.2 |
| INA226 by Rob Tillaart (current monitor) | 0.6.6 |

```sh
cp firmware/tracker/secrets.example.h firmware/tracker/secrets.h   # then fill in your values
arduino-cli compile --fqbn esp32:esp32:esp32c3 firmware/tracker
arduino-cli upload  --fqbn esp32:esp32:esp32c3 -p <port> firmware/tracker
```

Use `esp32:esp32:esp32` for the WROOM board. The default partition scheme already contains the
flash area for stored messages. The Serial Monitor runs at 115200 baud and accepts `saved`
(print stored messages) and `clear` (delete them).

## How the tracker is organized

| File | Job |
| --- | --- |
| `config.h` | Pins of both boards, timings, thresholds |
| `cellular` | SIM7600G: network, GNSS, MQTT, shutdown |
| `events` | Two queues, so a fuel theft never waits behind normal telemetry |
| `sensors` | Case, fuel cap and door switches, wake-up detection |
| `fuel` | Probe filter and theft checks |
| `obd_link` | ESP-NOW frames from the OBD-II node |
| `offline_store` | Messages kept in flash while there is no network |
| `payloads` | JSON messages, described in [docs/payload.md](../docs/payload.md) |
| `power` | Sleep and wake-up |

### Fuel theft checks

1. The analog probe falls 10 % within 1 second (WROOM board only).
2. The OBD-II fuel level falls 10 % within 10 minutes. This one prints to Serial only. The
   OBD-II node sends its own theft flag, and that flag raises the alarm.
3. The fuel cap was opened and the level did not rise by 2 % within 5 minutes.

### Sleep

The OBD-II node sends a frame at least every 30 seconds while the engine runs. After 5 minutes
without one, the tracker sends its last position, switches off the modem radio and sleeps for
one hour. An opened sensor wakes it early.

### OBD-II node

The node reads the CAN bus with an MCP2515 and sends one `ObdPacket` per update. Its firmware
is not part of this repository. `obd_packet.h` defines the frame, so any ESP32 that sends the
same 31 bytes works.
