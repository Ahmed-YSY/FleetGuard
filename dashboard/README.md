# Dashboard

Live map, sensor states, engine data, fuel alerts, trip reports and driver scores for the
FleetGuard tracker. A Node.js server reads the MQTT messages and streams them to the browser.

<img src="../docs/images/dashboard.jpg" alt="Dashboard with simulated data">

*The screenshot shows simulated data. The orders, drivers and customers are samples. Map data ©
[OpenStreetMap](https://www.openstreetmap.org/copyright) contributors.*

This is a modified copy of [moonr5/Vision](https://github.com/moonr5/Vision) (commit
`d0a16bd`). It has its own [license](LICENSE): free for academic use, commercial use needs an
agreement with moonr5. [MODIFICATIONS.md](MODIFICATIONS.md) lists what was changed here.

## Run it

Needs Node.js 18 or newer.

```sh
cd dashboard
npm install
cp .env.example .env      # set DASHBOARD_PASSWORD and your MQTT topic
npm start                 # http://localhost:3000
```

No tracker at hand? Send made-up messages from a second terminal:

```sh
npm run simulate                 # a drive through Jakarta
npm run simulate -- --events     # also opens a door and reports a fuel theft
```

| Command | Does |
| --- | --- |
| `npm test` | Server, login and database tests |
| `npm run lint` | ESLint |

## Settings

All settings are in `.env`, explained in [.env.example](.env.example). `MQTT_BROKER_URL` and
`MQTT_TOPIC` must match the tracker. PostgreSQL is optional. Without it the browser keeps its
own history in SQLite.

## Good to know

- The default broker is public. Anyone who knows the topic can read the vehicle position, so
  use your own broker with a login for real vehicles.
- Without `DASHBOARD_PASSWORD` the dashboard is open to everyone who can reach the server.
- The page loads its libraries from public CDNs and map tiles from OpenStreetMap. To draw the
  route along the roads it sends positions to the public OSRM server. All services and their
  terms are in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
- Before you track real drivers, read the part about personal data in the
  [legal notice](../NOTICE.md#personal-data).
- Gemini and Telegram are optional. Their keys are entered in the settings page and stay in
  the browser.
- The Python services for route and fleet analysis are not included. They are in the original
  repository, and the server connects to them if their URLs are set in `.env`.
