# Modifications

The license asks for the date and nature of every change. Base version: moonr5/Vision,
commit `d0a16bd` (18 June 2026). Changed for FleetGuard on 15 December 2026.

## Left out

- Python services, mobile app files, deployment files and the Arduino sketches
- Database sync that sent location data to a third-party cloud database

## Security

- Sign-in is checked on the server with `DASHBOARD_PASSWORD` and a session cookie. The
  password is no longer part of the page.
- Only `public/` is served. Before, every file in the project folder could be downloaded.
- Positions are no longer written to the server log.
- Removed the sign-up, password reset and social login buttons that had no function.
- Updated packages with known vulnerabilities.

## Fixes

- Database queries ignored their parameters, so every filtered lookup came back empty.
- Telemetry of a new device was not saved, because the device has to be registered first.
- One event could appear several times in the event log.
- A fuel theft was not shown, and a missing sensor value counted as an open sensor.
- Alarm messages have no speed, which looked like a sudden stop and lowered the driver score.
- The GPS speed is used when there is no OBD-II speed.
- `/health` crashed without a database, and `/api/twin/fleet` could not be reached.
- Requests no longer hang when an optional Python service is missing.
- Fixed an index in `schema.sql` and added the missing `safety_score` column.
- Sensor 1 is labelled "Device Case", as on the tracker.
- A sample order pointed to a missing driver, so the sample orders were not saved.

## Licenses and privacy

- The map shows the credits that OpenStreetMap, CARTO and Esri require. They were switched off.
- Replaced the "SGU" wordmark and the "Z" icon, and removed "SGU" from report titles.
- Removed the photos of real people from the sample drivers. Pictures are now initials drawn in
  the browser, so names are no longer sent to ui-avatars.com.
- Sample drivers have neutral names, example.com addresses and invalid phone numbers.

## Added

- MQTT broker and topic in `.env`
- `npm run simulate` for testing without hardware
- Tests for the login, the served files and the database service
- License notice on the sign-in page and in the settings
