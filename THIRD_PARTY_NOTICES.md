# Third-party notices

FleetGuard uses the parts below. They belong to their authors and keep their own licenses.

The libraries are not copied into this repository. The Arduino tools, npm and the browser
download them from their original sources. The repository contains no compiled firmware. Anyone
who shares compiled firmware must also follow the LGPL terms of the libraries marked with *.

## Firmware

| Part | License |
| --- | --- |
| [Arduino core for ESP32](https://github.com/espressif/arduino-esp32) * | LGPL-2.1 |
| [ESP-IDF](https://github.com/espressif/esp-idf) | Apache-2.0 |
| [TinyGSM](https://github.com/vshymanskyy/TinyGSM) * | LGPL-3.0 |
| [PubSubClient](https://github.com/knolleary/pubsubclient) | MIT |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | MIT |
| [WebSockets](https://github.com/Links2004/arduinoWebSockets) * (bench tools) | LGPL-2.1 |
| [INA226](https://github.com/RobTillaart/INA226) (current monitor) | MIT |

## Hardware

| Part | License |
| --- | --- |
| [KiCad libraries](https://www.kicad.org/libraries/license/): symbols and footprints in the project | CC BY-SA 4.0 with the KiCad exception for designs |
| `hardware/enclosure/PCB_ZB/PinSocket_*.ipt`: connector models converted from the KiCad 3D library | CC BY-SA 4.0 with the same exception |

## Dashboard server

| Part | License |
| --- | --- |
| [Express](https://github.com/expressjs/express) | MIT |
| [MQTT.js](https://github.com/mqttjs/MQTT.js) | MIT |
| [node-postgres](https://github.com/brianc/node-postgres) | MIT |
| [dotenv](https://github.com/motdotla/dotenv) | BSD-2-Clause |

These packages and the ones they need use the MIT, ISC, BSD or 0BSD license. The exact list is
in [dashboard/package-lock.json](dashboard/package-lock.json).

## Dashboard page

| Part | License |
| --- | --- |
| [Leaflet](https://github.com/Leaflet/Leaflet) | BSD-2-Clause |
| [Leaflet-Geoman Free](https://github.com/geoman-io/leaflet-geoman) | MIT |
| [Chart.js](https://github.com/chartjs/Chart.js) | MIT |
| [Turf.js](https://github.com/Turfjs/turf) | MIT |
| [jsPDF](https://github.com/parallax/jsPDF) and [AutoTable](https://github.com/simonbengtsson/jsPDF-AutoTable) | MIT |
| [sql.js](https://github.com/sql-js/sql.js) | MIT, SQLite is public domain |
| [Eclipse Paho JavaScript client](https://github.com/eclipse-paho/paho.mqtt.javascript) | EPL-1.0 or EDL-1.0 |
| [Tailwind CSS](https://github.com/tailwindlabs/tailwindcss) | MIT |
| [Material Symbols](https://github.com/google/material-design-icons) | Apache-2.0 |
| Fonts [Inter](https://github.com/rsms/inter) and [Lato](https://fonts.google.com/specimen/Lato) | OFL-1.1 |

## Online services

These services have their own terms. The defaults are meant for trying out the project. For
commercial or heavy use, get an account or run your own server.

| Service | Used for | Gets |
| --- | --- | --- |
| [OpenStreetMap](https://www.openstreetmap.org/copyright) ([tile policy](https://operations.osmfoundation.org/policies/tiles/)) | Street map. Data © OpenStreetMap contributors, ODbL | The map area on screen |
| [CARTO](https://carto.com/attributions) | Light and dark map | The map area on screen |
| [Esri World Imagery](https://www.esri.com/en-us/legal/terms/full-master-agreement) | Satellite map | The map area on screen |
| [OSRM demo server](https://project-osrm.org/) | Draws the route along the roads, noncommercial use only | Vehicle positions |
| [HiveMQ public broker](https://www.hivemq.com/mqtt/public-mqtt-broker/) | Default MQTT broker for tests | All messages, readable by anyone |
| [Google Gemini API](https://ai.google.dev/gemini-api/terms) | AI analyst, off until you enter a key | Vehicle data and your questions |
| [Telegram Bot API](https://core.telegram.org/bots/api) | Alerts, off until you enter a key | Alerts and reports |
| Google Fonts, cdnjs, jsDelivr, unpkg, Tailwind CDN | Fonts and libraries | The visitor's IP address |

The map credits in the corner of the map are required by the providers. Please keep them.
