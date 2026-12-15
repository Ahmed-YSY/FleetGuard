# Legal notice

FleetGuard is a prototype from a bachelor thesis. It is not a finished or certified product.
This page gives general information and is not legal advice.

## Who owns what

| Part | Copyright | License |
| --- | --- | --- |
| `firmware/`, `hardware/`, `docs/` and the files in the top folder | © 2026 Ahmed Yousef Saeed Khalifa | [LICENSE](LICENSE) |
| `dashboard/`, original version ([moonr5/Vision](https://github.com/moonr5/Vision)) | © 2025–2026 moonr5 | [dashboard/LICENSE](dashboard/LICENSE) |
| `dashboard/`, [changes for FleetGuard](dashboard/MODIFICATIONS.md) | © 2026 Ahmed Yousef Saeed Khalifa | same as the original |
| Libraries, fonts, maps and KiCad parts | their authors | [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) |

For commercial use you need two agreements: one with Ahmed Yousef Saeed Khalifa for the
firmware and hardware, and one with moonr5 for the dashboard.

## Names and trademarks

- "FleetGuard" is the working title of this student project. It has no connection to the
  Fleetguard® filter brand of Atmus Filtration Technologies or to Cummins.
- The project started as a thesis at Swiss German University. The university did not publish
  this repository and does not endorse it.
- Other product and company names, such as BMW, Mercedes-Benz, Espressif, SIMCom, Arduino,
  KiCad and Autodesk, belong to their owners. They are used only to say what the project was
  tested with or built from.

## Use it lawfully

- Install the tracker only in vehicles that you own, or with the owner's written permission.
- Hidden tracking of people is illegal in many countries. Tell the drivers about the tracker
  before you switch it on.

## Personal data

Positions, speeds and driving behaviour are personal data as soon as they can be linked to a
driver. Whoever runs the system is responsible for the data, not the authors. Depending on the
country, laws such as the Indonesian Personal Data Protection Law (Law No. 27 of 2022) or the
EU GDPR apply. Before real use, at least:

1. Tell drivers what is recorded, why, and for how long. Get their consent where the law asks
   for it.
2. Use your own MQTT broker with a login. The default broker is public.
3. Set `DASHBOARD_PASSWORD` and run the dashboard behind HTTPS.
4. Delete old data that you no longer need.

Online services get some of this data. The dashboard sends positions to the route service, and
to Google Gemini and Telegram if you switch them on. The list is in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md#online-services).

The repository contains no real vehicle or driver data. The people, companies and orders in the
dashboard are made up, and the screenshots show a simulated drive.

## Safety

- **Alarms can fail.** Do not rely on this device to prevent theft, accidents or injuries.
- **Vehicle.** The device is not approved as a vehicle part. Electronics on the OBD-II port can
  affect the vehicle and its warranty. Install and test it only while the vehicle is parked.
- **Batteries.** Lithium-ion cells can burn. Use protected cells, the right charger and a fuse,
  and keep them away from heat, water and fuel vapour.
- **Radio.** The device contains 4G, Wi-Fi and satellite navigation modules. Most countries
  require an approval before radio equipment is sold or used, for example the type certification
  in Indonesia, CE in the EU or FCC in the USA. The finished device has none of these, even if a
  module inside has its own approval.

## No warranty

Everything here is provided as is. See "No Liability" in [LICENSE](LICENSE) and sections 7 and 8
of [dashboard/LICENSE](dashboard/LICENSE).
