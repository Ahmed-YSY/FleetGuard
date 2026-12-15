# FleetGuard

[![CI](https://github.com/Ahmed-YSY/FleetGuard/actions/workflows/ci.yml/badge.svg)](https://github.com/Ahmed-YSY/FleetGuard/actions/workflows/ci.yml)
[![License: source available, noncommercial](https://img.shields.io/badge/license-source%20available%2C%20noncommercial-blue)](LICENSE)

A GPS tracker for trucks with its own solar-charged battery. It reports position, engine
data, fuel theft and opened doors over 4G, and keeps the data when there is no network.

The repository holds the whole system: firmware, PCB, enclosure and web dashboard.

<p>
  <img src="docs/images/tracker-open-case.jpg" width="330" alt="Tracker PCB with ESP32-C3 and SIM7600G in the open case">
  <img src="docs/images/power-system.jpg" width="328" alt="Solar panel, battery box and cable">
</p>

## What it does

- **Tracking.** Reads GNSS from the SIM7600G and publishes the position over MQTT.
- **Fuel theft.** Raises an alarm when the fuel level drops suddenly, or when the cap was
  opened and the level did not rise.
- **Tamper alarms.** Switches on the device case, the fuel cap and two cargo doors.
- **Engine data.** A second ESP32 reads speed, RPM, fuel level and more from the OBD-II port
  and sends them to the tracker over ESP-NOW.
- **Offline storage.** Messages are kept in flash while the network is down and sent later with
  their original time.
- **Own power.** Solar panel, three 18650 cells and deep sleep while the vehicle is parked.

## How it works

```mermaid
flowchart LR
    subgraph Vehicle
        OBD["OBD-II node<br/>ESP32 + MCP2515"] -- ESP-NOW --> TRK
        SW["Case, fuel cap,<br/>2 cargo doors"] --> TRK
        PWR["Solar panel<br/>+ battery"] --> TRK
        TRK["Tracker<br/>ESP32-C3 + SIM7600G"] <--> FLASH[("Flash storage")]
    end
    TRK -- "4G, MQTT" --> BROKER[("MQTT broker")]
    BROKER --> SERVER["Node.js server"]
    SERVER --> WEB["Web dashboard"]
```

<img src="docs/images/dashboard.jpg" alt="Dashboard showing a simulated drive through Jakarta">

*Dashboard with simulated data. Orders and drivers are samples. Map data ©
[OpenStreetMap](https://www.openstreetmap.org/copyright) contributors.*

## Test results

Measured on the prototype for my bachelor thesis (Mechatronics, Swiss German University,
June 2026):

| Test | Result |
| --- | --- |
| Transmission over 8 hours | 457 of 457 messages arrived |
| Simulated network outage | all stored messages were recovered |
| Time from alarm to dashboard | about 1 second |
| Battery, 10-hour run | 1.1 Ah used, which gives about 3.4 days on 9000 mAh without sun |
| OBD-II compatibility | BMW 320i, BMW Z4, Mercedes CLA |
| Parts cost | Rp 1,481,750 ([list](hardware/README.md#bill-of-materials)) |

> The firmware was restructured in December 2026. The new version compiles for both boards and
> the dashboard was tested with simulated messages, but it has not been run on the device yet.
> The results above come from the thesis version.

## Repository

| Folder | Content |
| --- | --- |
| [firmware/](firmware) | Tracker, OBD-II simulator and three bench tools |
| [hardware/](hardware) | KiCad board, wiring, Inventor enclosure, parts list |
| [dashboard/](dashboard) | Node.js server and web page |
| [docs/payload.md](docs/payload.md) | MQTT message format |

## Try it without hardware

Needs Node.js 18 or newer.

```sh
git clone https://github.com/Ahmed-YSY/FleetGuard.git
cd FleetGuard/dashboard
npm install
npm start                        # http://localhost:3000
npm run simulate -- --events     # in a second terminal
```

Both use a public test broker by default. Set your own topic in `.env` first if you don't want
to see other people's test messages. To build the device, start with [firmware/](firmware) and
[hardware/](hardware).

## Security

- Wi-Fi, SIM and MQTT logins go in `secrets.h` and `.env`. Both files are git-ignored.
- The default MQTT broker is public and has no encryption. For real vehicles, use your own
  broker with a login. The firmware does not support TLS yet.
- [SECURITY.md](SECURITY.md) lists the known limits and says how to report a problem.

## License and credits

Built by Ahmed Yousef Saeed Khalifa together with [moonr5](https://github.com/moonr5).

| Part | Copyright | License |
| --- | --- | --- |
| Firmware, hardware, documents | © 2026 Ahmed Yousef Saeed Khalifa | [PolyForm Strict 1.0.0 with extra permissions](LICENSE) |
| Dashboard, based on [moonr5/Vision](https://github.com/moonr5/Vision) | © 2025–2026 moonr5, changes © 2026 Ahmed Yousef Saeed Khalifa | [SGU Logistics Source Available License](dashboard/LICENSE) |
| Libraries, maps, fonts | their authors | [Third-party notices](THIRD_PARTY_NOTICES.md) |

You may study, build and run the project for noncommercial purposes. Commercial use, selling
devices and sharing copies need written permission. For a commercial license, open an issue with
the title "License request".

This is a prototype, not a certified product. Read the [legal notice](NOTICE.md) about personal
data, safety and radio approval before you put it in a vehicle. "FleetGuard" is a working title
and has no connection to the Fleetguard® filter brand.

To cite the project, use [CITATION.cff](CITATION.cff). To help, see
[CONTRIBUTING.md](CONTRIBUTING.md).
