# MW-KC01 – Key-Chain Temperature & Humidity Display

Morwave project folder. Current status: **Phase 0 – Requirements (v0.5 draft)**

| Folder | Contents |
|---|---|
| 00_OLD | Superseded versions of documents (archive – do not edit) |
| 00_Admin | Project plan, meeting notes, decisions log, budget |
| 01_Requirements | Project Requirements Document (PRD) – `MW-KC01_Project_Requirements_v0.5.md` |
| 02_Presentation | Device overview deck in the Morwave template – `MW-KC01_Device_Overview_v0.4.pptx` |
| 03_Hardware | Schematics, PCB layout, BOM, Gerbers (by revision: EVT / DVT / PVT) |
| 04_Firmware | ESP32-C3 firmware (`MW-KC01_Firmware/`), logo tools, programming-jig scripts |
| 05_Mechanical | Housing CAD, drawings, seal and lug design, 3D-print files |
| 06_Compliance | CE (EMC), EU Batteries Regulation, UN 38.3, RoHS/REACH, WEEE |
| 07_Suppliers_Quotes | Supplier contacts and quotes (display, LiPo cell, PCB assembly, moulding); files received from the supplier in `Supplier Documents/` (prefixed `YYYY MM DD - `) |
| 08_Testing | Power measurements, battery-life tests, IPX4 and drop test reports |
| 09_Reference | Original project brief, Morwave template, datasheets, XIAO reference |

## File naming
When a document is revised, move the previous version into `00_OLD` and keep only the current version in its working folder.

`MW-KC01_<Description>_v<major>.<minor>.<ext>` – e.g. `MW-KC01_Schematic_EVT_v1.0.pdf`

## Key decisions (11 Nov 2026)
- Processor: ESP32 family (variant chosen on cost, e.g. ESP32-C3); display fixed at 1.47" IPS
- LED lamp included in version 1
- Use profile: up to 10 temperature presses + 5 lamp uses per day
- Selling price €15 per unit to companies, including a minimal cardboard box per unit; first runs of 1,000 units per order
- Customers: companies, for give-aways at trade fairs and events

## Open decisions (see PRD §10)
1. Unit cost vs €15 price – supplier quotes, setup fee and volume tiers
2. Battery access approach for the EU Batteries Regulation (18 Feb 2027)
3. Final housing size
