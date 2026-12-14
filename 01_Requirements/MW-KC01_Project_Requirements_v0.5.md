# MW-KC01 – Key-Chain Temperature & Humidity Display
## Project Requirements Document (PRD)

| Item | Detail |
|---|---|
| Project code | MW-KC01 |
| Company | Morwave – *Waving the Future* |
| Document | Project Requirements Document |
| Version | v0.5 – DRAFT for review (on-screen battery indicator; Morwave default boot logo) |
| Date | 14 December 2026 |
| Owner | Max Chapman |
| Status | Draft – open items marked **[TBC]** |

---

## 1. Purpose and product concept

MW-KC01 is a small, battery-powered key-ring device that a company can give away as a promotional item. Each time the user presses its single button, the screen shows the **customer company's logo and catch-phrase**, then shows the **local temperature and humidity**, then switches itself fully off.

The business idea is a branded give-away: the customer's logo is seen every time the device is used. The temperature/humidity read-out gives the user a reason to keep pressing the button.

Version 1 also includes a small **LED lamp** that the user turns on with a double press.

The device is sold **business-to-business**. Companies order it with their logo and hand it out as a give-away at **trade fairs, exhibitions and similar events**.

### 1.1 Reference design

The concept is loosely based on the Seeed Studio **XIAO 1.47" IPS Touch Display (ESP32-S3 Plus)** development board:
https://www.seeedstudio.com/1-47-Inch-Touch-Display-Powered-by-XIAO-ESP32-S3-Plus-p-6996.html

MW-KC01 is a **new PCB designed from scratch**. It keeps an **ESP32-family** processor (the exact variant is chosen on cost) and a **1.47" IPS display** of the same class as the reference. It removes everything the product does not need.

| Reference board feature | MW-KC01 |
|---|---|
| ESP32-S3 compute | **Keep ESP32 family** – variant chosen on cost (e.g. ESP32-C3) |
| 1.47" IPS display | **Keep**, without touch |
| Battery connector / charging | **Keep**, redesigned for a small LiPo and USB-C |
| User buttons | **Reduce** to one button |
| Wi-Fi / Bluetooth | **Remove** (radio never enabled) |
| Touch panel | **Remove** |
| Microphone / voice | **Remove** |
| IMU / motion sensing | **Remove** |
| MicroSD slot | **Remove** |
| — | **Add** temperature and humidity sensor |
| — | **Add** white LED lamp (included in v1) |
| — | **Add** programming contact pads (internal only) |

---

## 2. Scope

**In scope:** PCB electronics design, firmware, the key-ring housing, the per-customer logo programming process, prototype build and test, and compliance planning for the EU market.

**Out of scope:** wireless connectivity, mobile app, data logging, cloud services, and changing the logo after the device is sealed.

### 2.1 Market and commercial targets

| ID | Target | Value |
|---|---|---|
| COM-01 | Customer | Companies (B2B). The device is a branded give-away for trade fairs, exhibitions and events. |
| COM-02 | Selling price to companies | **€15 per unit, including a minimal cardboard box for each unit** (assumed excluding VAT and delivery [TBC]) |
| COM-03 | Order size | **1,000 units per order** (per logo) for the first production runs, increasing as demand grows |
| COM-04 | Target manufactured cost | **≤ €7.50 per unit** at 1,000 units, i.e. about 50 % gross margin [TBC – assumed margin] |
| COM-05 | Out-of-box use | Devices arrive charged and work the moment they are handed out at the fair (see PR-07). |
| COM-06 | One-off costs | Moulding tools, CE testing and programming jig are one-off costs. They are **not** charged into the €15 unit price for the first 1,000 units (see 2.2). |

### 2.2 First cost check (rough estimate – to be replaced by supplier quotes)

These are **order-of-magnitude estimates for 1,000 units**, not quotes.

| Item | Estimated cost per unit |
|---|---|
| ESP32-C3 with internal flash + crystal | €1.20 – 1.80 |
| 1.47" IPS display | €2.50 – 4.00 |
| 120 mAh LiPo cell with protection | €0.90 – 1.60 |
| Temperature / humidity sensor (SHT4x / SHTC3 class) | €0.70 – 1.30 |
| Charger, LDO, MOSFETs, LED, USB-C, passives | €1.00 – 1.50 |
| 2-layer PCB (4-layer if layout needs it) | €0.30 – 0.60 |
| SMT assembly, programming and test | €1.50 – 3.00 |
| Housing, window, button membrane, screws | €1.00 – 2.00 |
| Per-unit minimal cardboard box (incl. in €15) + share of shipping carton | €0.20 – 0.60 |
| **Total (incl. packaging)** | **≈ €9.30 – 16.40** |

| One-off cost | Estimate |
|---|---|
| Injection-moulding tools (housing, button) | €8,000 – 25,000 |
| EMC / CE testing | €3,000 – 8,000 |
| Programming / test jig | €1,000 – 3,000 |

**Fixed by decision (11 Nov 2026):** the processor stays in the **ESP32 family** (the variant is open) and the display stays **1.47" IPS**. The cost estimate above already uses the cheapest suitable variant, the ESP32-C3.

**Finding:** even with an ESP32-C3, the estimated unit cost at 1,000 units, including the per-unit cardboard box, is **≈ €9.30 – 16.40**. That is above a €7.50 target for 50 % margin, and the top of the range is above the €15 price. Spread over only 1,000 units, the one-off costs would add another €12 – 36 per unit. Levers that keep the ESP32 and the 1.47" display:

1. **ESP32-C3 (or ESP32-C2) instead of ESP32-S3.** Saves about €0.80 – 1.20 per unit. Both are single-core RISC-V chips with internal flash, which is enough for a 320 × 172 logo and the read-out screens.
2. **2-layer PCB**, a lower-cost sensor and a 120 mAh cell (already in the table).
3. **Volume pricing on the display and cell.** Buy in 5,000-piece lots from one source and hold stock across customer orders. This is the biggest remaining lever.
4. **Recover one-off costs separately.** Charge a per-order setup fee for artwork check and programming set-up, and spread tooling over the forecast volume, not over the first 1,000 units.
5. **Volume tiers.** €15 applies at 1,000 units, with lower prices at 2,500 and 5,000+ units. Or add a small surcharge for the first 1,000-unit runs.
6. **Get real quotes** for the display, cell, PCB assembly and moulding. The ranges above are estimates and may come in lower at the real supplier.

**Next step:** request quotes from 2–3 suppliers for each major item (display, LiPo cell, PCB assembly, moulding) before the EVT PCB is designed.

---

## 3. User operation (functional requirements)

### 3.1 Normal cycle – single press

| Step | Time | What the user sees |
|---|---|---|
| 0 | — | Device fully off. Screen dark. |
| 1 | Press | User presses the button once. Device powers on. |
| 2 | 0 – 2 s | Customer **logo + catch-phrase**, full screen, **landscape**. |
| 3 | ~0.3 s | Logo is **wiped from right to left** and replaced by the read-out. |
| 4 | 5 s | **Temperature (°C) and relative humidity (%RH)**, large digits. |
| 5 | End | Device switches **fully off** until the next press. |

Total on-time per press: about 8 s.

### 3.2 LED lamp – double press (included in v1)

| Step | Behaviour |
|---|---|
| 1 | User presses the button twice within ~400 ms. |
| 2 | White LED lamp turns on. The screen may stay off or show a lamp icon [TBC]. |
| 3 | After **20 s** the lamp turns off automatically. |
| 4 | Device returns to fully off. |
| — | A single press while the lamp is on turns it off early [TBC]. |

### 3.3 Functional requirement list

| ID | Requirement | Priority |
|---|---|---|
| FR-01 | One push-button is the only user control. | Must |
| FR-02 | A single press powers the device on from a fully-off state. | Must |
| FR-03 | On power-up the stored logo and catch-phrase are shown full-screen in landscape for 2 s (±0.2 s). | Must |
| FR-04 | The logo screen is replaced by a right-to-left wipe transition (≤ 0.5 s). | Must |
| FR-05 | Temperature and humidity are shown for 5 s (±0.2 s). | Must |
| FR-06 | After the read-out the device returns to a fully-off state, drawing less than 5 µA. | Must |
| FR-07 | Temperature is shown in °C only, with 0.1 °C resolution. There is no °F option. | Must |
| FR-08 | Humidity is shown in %RH with 1 %RH resolution. | Must |
| FR-09 | The sensor reading is taken within the first 200 ms after power-up, before the display and MCU warm the device. | Must |
| FR-10 | A battery charge indicator (battery icon with 4 level segments) is shown at the top right of the read-out screen. Below ~15 % the icon is shown in red. | Must |
| FR-11 | Double press turns on the LED lamp for 20 s, then the device turns off. | Must |
| FR-12 | The device charges through a single USB-C port. | Must |
| FR-13 | A charge indicator (LED or on-screen symbol while plugged in) shows charging and charge complete. | Should |
| FR-14 | The logo, catch-phrase and firmware can be loaded **only** through contact pads on the bare PCB, before it is fitted in the housing. | Must |
| FR-15 | The USB-C port carries power only. It gives no data or programming access. | Must |
| FR-16 | A button held down during transport must not drain the battery (long-press lock-out or timeout). | Should |
| FR-17 | Default boot logo: Morwave tagline lockup, blue, with the motto "Waving the Future" (`Logo/Morwave - Lockup Tagline - Blue - 700x117.png`), scaled to fit 320 × 172 on a white background. It is used on prototypes and Morwave's own units; a customer order replaces it with the customer's artwork. | Must |

---

## 4. Electronics requirements

### 4.1 Block diagram

```
          USB-C (power only)
                │
        ┌───────▼────────┐      ┌──────────────┐
        │ LiPo charger   │──────│ LiPo cell    │
        │ + protection   │      │ ~120 mAh     │
        └───────┬────────┘      └──────────────┘
                │ VBAT
        ┌───────▼────────┐  ◄── single button (wake + input)
        │ Power latch    │
        │ + 3.3 V LDO    │◄── PWR_HOLD from MCU
        └───────┬────────┘
                │ 3V3
   ┌────────────┼──────────────┬─────────────┬────────────┐
   ▼            ▼              ▼             ▼            ▼
ESP32-C3   1.47" IPS LCD    T/RH sensor   White LED    Programming
(RF off)   (SPI, no touch)  (I²C)         (MOSFET)     pads (UART/USB)
```

### 4.2 Component requirements

| ID | Block | Requirement | Suggested part / approach (to be confirmed) |
|---|---|---|---|
| HW-01 | Compute | **ESP32 family (fixed).** Variant chosen on cost, with internal flash, chip-down to save space. RF is never used. Must hold the firmware plus one 320 × 172 logo image. | ESP32-C3FH4 (4 MB internal flash) preferred. ESP32-C2 if it is cheaper and fits. ESP32-S3 is the fallback. |
| HW-02 | Display | **1.47" IPS TFT (fixed)**, 172 × 320 px, used in landscape (320 × 172). SPI interface. No touch. | ST7789-class 1.47" module, same class as the XIAO reference |
| HW-03 | Backlight | Backlight current set by PWM so brightness can be traded against battery life. | MCU PWM to backlight driver |
| HW-04 | T/RH sensor | Accuracy of ±0.3 °C or better and ±2 %RH or better. I²C. Idle current below 1 µA. | Sensirion SHT4x or SHTC3 class, ideally with a factory-fitted PTFE membrane cover |
| HW-05 | Sensor placement | Sensor sits at the PCB edge on a thermally isolated "tongue" (routed slots), next to the housing vent, away from the LDO, MCU and backlight. | PCB layout rule |
| HW-06 | Power switching | True power-off: the button switches on a load switch or latch, the MCU holds power through PWR_HOLD, then releases it to switch off. The button is also read by a GPIO to detect a double press. | P-MOSFET latch, or a push-button controller IC |
| HW-07 | Regulator | 3.3 V LDO with low quiescent current, ≥ 300 mA peak. | Low-Iq LDO |
| HW-08 | Charger | Single-cell LiPo linear charger, 4.2 V. Charge current around 0.5–1 C (≈ 60–120 mA). Charging allowed only between 0 and 45 °C (NTC or charger thermal limit). | MCP73831 / TP4054-class charger |
| HW-09 | Protection | Over-charge, over-discharge, over-current and short-circuit protection for the cell. | Protection on the cell pack, or DW01A + dual-FET on the PCB |
| HW-10 | USB-C | USB-C receptacle wired for power only. CC1/CC2 each have a 5.1 kΩ pull-down so all USB-C chargers supply 5 V. D+/D− not connected to the connector. | Mid-mount or water-resistant USB-C receptacle |
| HW-11 | Battery monitor | Battery voltage read by ADC through a switched divider, so the divider draws no current when the device is off. | — |
| HW-12 | LED lamp | One high-brightness white LED, ~20 mA, switched by MOSFET, behind a light-pipe window. | PLCC-2 / 0603 white LED |
| HW-13 | Programming pads | Pads for 3V3, GND, EN, IO0 (BOOT), U0TXD, U0RXD, plus USB D+/D− for native USB flashing. Compatible with a pogo-pin jig or Tag-Connect. Not reachable once the device is assembled. | Tag-Connect TC2030 footprint or 2.54 / 1.27 mm pogo pads |
| HW-14 | ESD | ESD protection on USB-C VBUS and on the button line. | TVS diodes |
| HW-15 | PCB | 2-layer preferred (4-layer only if the layout needs it), ≤ 0.8 mm thick, smallest outline that fits the display footprint. | — |

### 4.3 Firmware requirements

| ID | Requirement |
|---|---|
| FW-01 | Wi-Fi and Bluetooth are never initialised. RF calibration is disabled. |
| FW-02 | Boot to logo in ≤ 500 ms. Fast boot: skip bootloader logging and shorten flash checks. |
| FW-03 | Read the sensor first, then turn on the display. |
| FW-04 | Logo and catch-phrase are stored as a separate flash partition, so they can be changed per customer without rebuilding the firmware. |
| FW-05 | Logo screen 2.0 s → right-to-left wipe → T/RH screen 5.0 s → release PWR_HOLD. |
| FW-06 | Double-press window ~400 ms. If a second press arrives while the logo is showing, switch to lamp mode. |
| FW-07 | Lamp mode 20 s, then power off. |
| FW-08 | Low-battery handling: below the cut-off voltage, show a "charge me" icon for 2 s and power off. |
| FW-09 | Production test mode, entered through the programming pads: display test pattern, sensor read, LED, battery ADC, button. |
| FW-10 | Optional: flash encryption and disabled JTAG to protect customer artwork and firmware [TBC]. |
| FW-11 | The battery voltage is sampled no earlier than 300 ms after power-up, because the 1 MΩ / 1 MΩ divider with 100 nF (C16) needs that long to settle. The level thresholds are calibrated on the prototype with the backlight on. |

---

## 5. Power and battery

### 5.1 Requirement

| ID | Requirement |
|---|---|
| PWR-01 | Target battery life: **about 1 month** of normal use on one charge. |
| PWR-02 | If the battery needed for 1 month is too large for the housing, reduce capacity, but battery life must **never be less than 2 weeks**. |
| PWR-03 | Rechargeable lithium battery (LiPo pouch), charged through USB-C. |

### 5.2 Reference use profile (agreed)

* **10** temperature / humidity presses per day (maximum)
* **5** lamp uses per day (maximum)
* Device fully off for the rest of the time

### 5.3 Power budget (estimate – to be measured on the prototype)

| State | Current | Time | Charge |
|---|---|---|---|
| Active cycle (MCU + display + backlight) | ~60 mA | ~8 s per press | 0.133 mAh per press |
| Lamp (LED + MCU) | ~45 mA | 20 s per use | 0.25 mAh per use |
| Fully off (LDO off, protection IC, leakage) | ~3 µA | 24 h | 0.07 mAh per day |
| **Daily total (reference profile: 10 presses + 5 lamp uses)** | | | **≈ 2.7 mAh per day** |

### 5.4 Battery sizing

Usable capacity is taken as 80 % of nominal. This allows for cut-off voltage, cold temperatures, ageing and self-discharge.

Battery life at the agreed maximum use (10 presses + 5 lamp uses per day):

| Nominal LiPo | Days per charge |
|---|---|
| 80 mAh | 24 days |
| 100 mAh | 30 days |
| **120 mAh** | **36 days** |
| 150 mAh | 45 days |

Because this is the **maximum** daily use, real users will usually get longer.

**Conclusion:** about **100 mAh nominal is the minimum** for 30 days. **120 mAh is recommended**: it gives about 20 % margin for estimate error and saves space and cost compared with 150 mAh [cell size TBC with supplier]. If the prototype measurements come out worse than estimated, step up to 150 mAh. An 80 mAh cell still gives about 24 days, which meets the 2-week minimum.

At this use profile the **lamp takes about half of the daily energy**. Lamp brightness (LED current) is therefore the second lever to tune, after display backlight.

The biggest single factor is **display backlight current**. Lowering the backlight by 30 % extends battery life by roughly 15–20 %.

---

## 6. Mechanical and housing requirements

| ID | Requirement |
|---|---|
| ME-01 | Key-ring format, with a moulded or metal-insert key-ring lug that withstands a pull of ≥ 50 N [TBC]. |
| ME-02 | Smallest possible housing. **Target envelope ≈ 30 × 50 × 12 mm**, lug excluded [TBC after display and battery selection]. |
| ME-03 | Display visible through a clear, scratch-resistant window (PC or PMMA with hard coat, or glass), sealed to the housing. |
| ME-04 | Temperature/humidity sensor exposed to ambient air through a vent, protected by a PTFE membrane that lets air and moisture vapour through but blocks liquid. |
| ME-05 | One button, sealed (for example a silicone membrane over a tactile switch), with a clear tactile click. |
| ME-06 | USB-C port protected against splashes: a sealed or water-resistant receptacle, or a rubber flap. |
| ME-07 | **Ingress protection: IPX4** (splashing water from any direction), covering everyday handbag liquids such as water, coffee, soft drinks and hand cream. Dust: IP5X target [TBC]. |
| ME-08 | Withstands 1.5 m drops onto hard floor (6 faces, 2 drops each) without loss of function. |
| ME-09 | Material: PC/ABS or PC, resistant to common cosmetics and hand sanitiser. |
| ME-10 | The customer logo can also be pad-printed or laser-marked on the housing (back or front bezel) for visibility on the fair stand. [Should]. |
| ME-11 | Battery access must meet the EU Batteries Regulation. **See section 8 – this is a design-driving open item.** |

### 6.1 Environmental

| Parameter | Requirement |
|---|---|
| Operating temperature | −10 °C to +50 °C |
| Charging temperature | 0 °C to +45 °C |
| Storage | −20 °C to +60 °C |
| Humidity | 0 – 95 %RH, non-condensing |

---

## 7. Production and programming

| ID | Requirement |
|---|---|
| PR-01 | PCBs are programmed bare, on a pogo-pin jig, before they go into the housing. |
| PR-02 | Programming station loads: (1) firmware, (2) the customer logo + catch-phrase partition, (3) the device serial number. |
| PR-03 | Self-test runs on the jig: display, sensor plausibility, LED, button, charge path, off-current < 5 µA. |
| PR-04 | Per-customer artwork follows a defined input format: PNG, 320 × 172 px landscape, with a supplied template and colour limits. |
| PR-05 | After the housing is closed, the device cannot be reprogrammed. |
| PR-06 | Standard order: **1,000 units per logo version**. Production set-up (jig, firmware build, logo file) is reusable for repeat orders of the same logo. |
| PR-07 | Ship devices **charged to about 50–60 %**, so they work straight out of the box at the fair while staying within safe storage practice. In the off state the charge lasts for months. |
| PR-08 | **Each unit in its own minimal cardboard box** (recyclable, mono-material cardboard, no plastic window or foam where possible). This is included in the €15 price. |
| PR-09 | Box carries the minimum legal marking: product name, CE mark, WEEE bin symbol, battery information, manufacturer / importer address, and a short "press once / press twice" instruction. A printed customer logo on the box is an optional extra [TBC]. |
| PR-10 | Boxed units ship in master cartons of 50 – 100 for easy hand-out at the fair, labelled for lithium-ion batteries contained in equipment. |

---

## 8. Compliance (EU market) – initial view

| Topic | Note |
|---|---|
| CE – EMC | EN 55032 / EN 55035 testing required. |
| Radio (RED) | Every ESP32 variant contains a radio. In this product the radio is never enabled and no antenna is fitted. **Confirm with a test lab** whether the product falls under RED or only EMC. |
| RoHS / REACH | All components and housing materials must comply. |
| WEEE | Producer registration in Austria and in each target country. |
| **EU Batteries Regulation (EU) 2023/1542** | From **18 February 2027**, portable batteries in products placed on the EU market must as a rule be **readily removable and replaceable by the end user**. Exemptions are narrow. Products for wet environments must be designed to operate *primarily* in splashing water and be washable or rinseable, and an IP rating alone is not enough to qualify. **A sealed key-ring with a glued-in battery is therefore unlikely to be compliant.** Plan for a back cover opened with a common tool (e.g. a standard screwdriver) and a battery on a connector, and get legal confirmation. Battery labelling and QR-code duties also apply. |
| Transport | The LiPo cell must have UN 38.3 test reports. The product ships under the rules for lithium-ion batteries contained in equipment. |
| Battery safety | IEC 62133-2 certified cell. |
| Packaging | Packaging placed on the Austrian / EU market must be licensed through a packaging compliance scheme (e.g. ARA in Austria), and must follow the EU Packaging and Packaging Waste Regulation (PPWR) as it phases in. Minimal mono-material cardboard keeps this simple. |
| Product safety | GPSR (EU General Product Safety Regulation). Small parts and age warning: not intended for children under 3, or under 14 if it is used as a promotional item [TBC]. |

---

## 9. Development plan (draft)

| Phase | Deliverable | Gate |
|---|---|---|
| 0. Requirements | This PRD, approved | PRD sign-off |
| 1. Proof of concept | XIAO 1.47" board + SHT4x breakout. Firmware demo of the full cycle. Measure real currents. | Power budget confirmed |
| 2. EVT PCB | Schematic, 2-layer layout, 5–10 boards | Electrical function OK |
| 3. Housing proto | 3D-printed housings, then SLA, with seals | Fit, IPX4 pre-test, drop |
| 4. DVT | Refined PCB + soft-tool housings, 50 units | EMC pre-scan, battery life test |
| 5. PVT | Production tooling, programming jig, 200–500 units | Compliance testing, CE file |
| 6. Production | First customer order – 1,000 units | — |

---

## 10. Open questions [TBC]

1. **Unit cost vs €15 price** (section 2.2): get supplier quotes, and decide how one-off costs are recovered (setup fee, volume tiers).
2. Final **housing size target**, and whether a removable back cover is acceptable for the design.
3. **Battery removability** approach under EU 2023/1542 (section 8). This needs a legal and compliance check before the housing design starts.
4. ~~°C or °F~~ – decided 14 Dec 2026: °C only.
5. Customer **artwork process**: who prepares and checks the logo files?
6. Colour or material options for the housing per customer.
7. Is the €15 price excluding VAT, and does it include delivery to the customer?
8. On-screen **charging** symbol while USB-C is plugged in (FR-13): the parts list shows no USB-detect signal to the processor, so the current board may only support the indicator LED. To be confirmed against the schematic.

### 10.1 Decisions log

| Date | Decision |
|---|---|
| 11 Nov 2026 | LED lamp (double press, 20 s) is **included in version 1**. |
| 11 Nov 2026 | Use profile: up to **10 temperature presses** and **5 lamp uses** per day. |
| 11 Nov 2026 | Target selling price **€15 per unit**. |
| 11 Nov 2026 | First production runs of **1,000 units per order**, increasing with demand. |
| 11 Nov 2026 | Processor stays in the **ESP32 family**; the variant is chosen on cost. |
| 11 Nov 2026 | Display stays **1.47" IPS**. |
| 11 Nov 2026 | **€15 per unit** selling price to companies **includes a minimal cardboard box for each unit**. |
| 11 Nov 2026 | Customers are **companies**, using the device as a give-away at **trade fairs** and similar events. |
| 14 Dec 2026 | A **battery charge indicator** is shown on the display (FR-10, raised from Should to Must). |
| 14 Dec 2026 | Firmware is written in **C++**. |
| 14 Dec 2026 | Temperature is shown in **°C only**. |
| 14 Dec 2026 | Default boot logo is the **Morwave tagline lockup, blue** (FR-17). Alternative: stacked logo (black) with the motto placed separately underneath. |

---

## 11. Assumptions

* All current figures in section 5 are engineering estimates. They will be replaced by measurements in Phase 1.
* Part numbers are suggestions only. Final selection depends on availability, price and size.
* Dimensions are targets until the display module and battery cell are selected.

---

*Morwave – Waving the Future*
