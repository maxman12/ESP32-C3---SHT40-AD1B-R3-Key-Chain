# MW-KC01 schematic review

| Item | Detail |
|---|---|
| Reviewed | `2026 12 16 - MW-KC01_原理图_20261216.kicad_sch` |
| Compared with | PRD v0.5; supplier's function and flashing description V1.0 (`07_Suppliers_Quotes/Supplier Documents/2026 12 02 - MW-KC01_功能实现与操作烧录说明_20261202.docx`) |
| Date | 16 December 2026 |

**Verdict:** the circuit matches the required functions and I found no wiring error that stops it working. Items 1–3 below should be settled before boards are ordered.

**Limits:** connectivity was extracted from the file with a script, because the local KiCad (9.0) cannot open this KiCad 10 file, so no ERC was run. PCB layout, footprints and the display module drawing were not checked. Nothing has been tested on hardware.

## 1. Pin map

| Signal | GPIO | Signal | GPIO |
|---|---|---|---|
| LCD SCLK / MOSI / CS | 6 / 7 / 10 | SHT40 SDA / SCL | 0 / 1 |
| LCD DC / RST | 4 / 5 | Button (high = pressed) | 18 |
| Backlight PWM | 3 | PWR_HOLD (high = stay on) | 19 |
| Battery ADC (VSYS/2) | 2 | Lamp (low = on) | 8 |
| BOOT | 9 | UART RXD / TXD | 20 / 21 |

## 2. Checked and in order

- Power latch (Q1, Q2, D6): no current path when off. The sheet estimates 4 µA worst case, within the 5 µA of FR-06 (to be measured).
- Button reading through Q3, lamp switch Q4, charger (100 mA), LDO, USB-C CC resistors, ESD diodes.
- SHT40 wiring and pull-ups; GPIO8 and GPIO9 pull-ups for download mode.
- Backlight constant-current loop: 0–100 % duty gives 0–60 mA.

## 3. Findings

### Before ordering boards

1. **The two supplier documents disagree on parts.**

   | Item | Schematic | Description V1.0 |
   |---|---|---|
   | Display connection (J2) | 0.7 mm FPC soldered directly | 0.5 mm flip-lock socket AFC01-S12FCA-00 |
   | Backlight transistor (Q5) | 2N7002 | AO3400A |
   | Off-current limit | 4 µA estimate | pass if < 100 µA |

   Ask which is current. The sheet also says the display module is not yet fixed, so its 12 pins must be checked against the chosen module. The off-current limit should be 5 µA (FR-06).

2. **Lamp current can exceed the LED rating.** R13 = 20 Ω gives about 20 mA at VF 2.9 V and 25 mA at 2.8 V. The description quotes a 20 mA rating for D4 and suggests 27 Ω. Measure on the first sample.

3. **No cell protection, reverse-polarity protection or battery temperature sensing on the board.** The cell must include its own protection (HW-09) and J3 polarity must be verified. HW-08 asks for charging only at 0–45 °C; the charger does not monitor the cell's temperature.

### Check on the first boards

4. **GPIO19 (PWR_HOLD) is a USB pin with a pull-up enabled from reset.** The board therefore latches itself on before the firmware runs. This is harmless for a normal press, but the firmware must remove the pull-up to switch off. It now does.
5. **GPIO2 note on the sheet is doubtful.** It relies on an internal 45 kΩ pull-up at reset, but Espressif lists GPIO2 as floating. With C16 still charging, the pin is probably low at start-up. Espressif says GPIO2 does not select the boot mode but recommends a pull-up against glitches. Test repeated cold starts; consider adding a pull-up footprint.
6. **VDD_SPI (pin 18) is tied to +3V3**, while the sheet's own note says it should only have a 1 µF capacitor. Espressif's guidelines allow external supply at 3.0 V or more. Ask the supplier to confirm, especially for a nearly empty battery.
7. **Programming jig.** With only 3V3 on J4, VSYS is not powered, so the backlight, button and battery reading cannot be tested. The jig also needs battery voltage on J3 for the self-test.

### Product limits

8. **No charging or USB-present signal reaches the processor.** FR-13 is met by LED D2 only; an on-screen charging symbol is not possible.
9. **Low battery.** The backlight starts to dim at about 3.4 V (sheet) or 3.55 V (description), and below about 3.35 V the 3.3 V rail drops with the battery.

## 4. Firmware changes

- Product pin map filled in; the product board is now the default build target.
- USB function and pull-up removed from GPIO18/19; USB console disabled.
- PWR_HOLD held low in deep sleep, for the case of a button held down after switch-off.

Both targets (product and dev board) build, and the PC tests pass.

## 5. Questions for the supplier

1. Which is current for J2 and Q5: the schematic or the description?
2. Which display module is chosen, and can we have its drawing?
3. Is VDD_SPI on +3V3 intended?
4. Can a GPIO2 pull-up footprint be added?
5. Please send the design note (设计说明 20261119) and PCB layout.
