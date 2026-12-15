# Hardware

| Folder | Content |
| --- | --- |
| [pcb/](pcb) | KiCad 9 project, [schematic as PDF](pcb/schematic.pdf), Gerber and drill files |
| [enclosure/](enclosure) | Autodesk Inventor parts and assembly |
| [bom/](bom) | Bill of materials as CSV |

## PCB

<img src="../docs/images/pcb-top.png" width="560" alt="Top side of the tracker board">

Two layers, 106.55 x 66.05 mm, 1.6 mm thick. The board holds an ESP32-C3-DevKitM-1, the
header for the SIM7600G module, and one connector for each security switch. 5 V comes in at
`Power_Source1`. `Solar_Source` only holds the panel wires and has no traces.

The Gerber files in `pcb/gerbers` were exported from the board in this folder. The KiCad
design rule check reports no errors and no unconnected pads.

## Wiring

All switches connect their pin to GND. Closed reads LOW, open reads HIGH and raises an alarm.

| Function | Board label | ESP32-C3 (PCB) | ESP32-WROOM (hand-wired) |
| --- | --- | --- | --- |
| From SIM7600G TXD | J2 `T` | GPIO18 | GPIO12 |
| To SIM7600G RXD | J2 `R` | GPIO19 | GPIO14 |
| SIM7600G power key | J2 `K` | GPIO4 | GPIO27 |
| Device case switch | `SW1` | GPIO2 | GPIO33 |
| Fuel cap switch | `SW2` | GPIO3 | GPIO32 |
| Cargo door 1 | `SW_MG3` | GPIO1 | GPIO15 |
| Cargo door 2 | `SW_MG4` | GPIO10 | GPIO18 |
| Sleep button | not on the PCB | GPIO6 | GPIO26 |
| Deep-sleep button | BOOT button | GPIO9 | GPIO25 |
| Analog fuel probe | not on the PCB | none | GPIO34 |

Things to know before building one:

- **Pull-ups.** The board has no pull-up resistors, the firmware uses the internal ones. For a
  new build, add 10 kOhm from each switch pin to 3V3. This makes the wake-up from deep sleep
  more reliable, mainly on the ESP32-C3.
- **Wake-up pins.** On the ESP32-C3, the case, fuel cap and door 1 can wake the tracker. On
  the WROOM it is the fuel cap and door 1. The other switches are checked at the next wake-up,
  at most one hour later.
- **Modem supply.** The SIM7600G draws short current peaks. Keep the 5 V wires short and thick.

## Power

<img src="../docs/images/power-system.jpg" width="360" alt="Solar panel, battery box and cable">

A 6 W panel charges three 18650 cells in parallel (9000 mAh) through a CN3791 module. An
XL6009 converter makes the 5 V supply, and protection boards cut off the cells when they are
empty.

## Enclosure

<img src="../docs/images/enclosure-render.jpg" width="420" alt="Closed enclosure">

A 3D-printed case in two parts with a lip and groove between them. A limit switch inside
reports when it is opened. Open `Ahmeds_Case_Assembly.iam` in Inventor and keep the file names
as they are, because the assembly refers to them.

## Bill of materials

| No | Component | Specification | Qty | Total (Rp) |
| ---: | --- | --- | ---: | ---: |
| 1 | ESP32-C3-DevKitM-1 | Wi-Fi, Bluetooth | 1 | 48,500 |
| 2 | Micro limit switch | Case and fuel cap | 2 | 7,000 |
| 3 | Magnetic reed switch | MC-38 | 2 | 15,000 |
| 4 | Solar charger module | CN3791 6 V | 1 | 38,000 |
| 5 | Battery holder | 3 cells in parallel | 1 | 14,000 |
| 6 | Solar panel | Monocrystalline 6 W 6 V | 1 | 89,000 |
| 7 | 18650 cell | 3000 mAh | 3 | 225,000 |
| 8 | Battery protection board (BMS) | 1S 15 A | 2 | 16,000 |
| 9 | SIM7600G module | 4G LTE and GNSS | 1 | 985,000 |
| 10 | Boost converter | XL6009 | 1 | 26,000 |
| 11 | Battery charger | TP5100 | 2 | 18,250 |
| | **Total** | | **17** | **1,481,750** |

Prices are from 2026, without PCB, 3D printing and the OBD-II node.

## Before you build one

The device is a prototype with lithium-ion cells and radio modules, and it has no vehicle or radio
approval. Read the [legal notice](../NOTICE.md) first. The design files are for noncommercial use,
see [LICENSE](../LICENSE).
