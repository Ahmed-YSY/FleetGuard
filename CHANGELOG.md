# Changelog

## 2.0.0 (unreleased)

Restructured for the public repository. Compiled for ESP32-C3 and ESP32, not yet run on the
device.

### Firmware

- Split the tracker sketch into modules. The pins of both boards are in `config.h`, private
  values moved to `secrets.h`.
- Sensors now wake the tracker from deep sleep, and the alarm is sent after the wake-up.
- A cap opened before sleep is still checked for a missing refuel.
- New messages no longer overwrite stored ones that were not uploaded yet. When the flash is
  full, the oldest messages go first.
- No fuel theft alarm without a live fuel reading, and no false door alarms at start-up.
- Latitude and longitude are read as double, which keeps the last decimals.
- Waiting alarms are sent before the tracker goes to sleep.
- Added the UTC time of the event to every message.
- The default topic is now `fleetguard/device01/telemetry`.

### Bench tools

- Current monitor: correct INA226 calibration, and amp-hours based on the measured time.
- Battery monitor: the run time starts at zero, and smoothing changes the graph only.
- Fuel monitor: waits for a full filter window before it sets the baseline.

### Hardware

- Renamed the KiCad project and exported one set of Gerber and drill files.
- Added wiring tables for both boards and a parts list as CSV.

### License

- The firmware and hardware now use the PolyForm Strict License 1.0.0 with extra permissions for
  evaluation, contributions and quoting. It replaces the "all rights reserved" text of 1.0.0.
- Added a legal notice, third-party notices, a security policy, contribution rules and a
  citation file. Every firmware file names its copyright and license.

### Dashboard

- Added the web dashboard, based on moonr5/Vision. Changes are listed in
  `dashboard/MODIFICATIONS.md`.

## 1.0.0 (June 2026)

First public version.
