# MW-KC01 firmware (ESP32-C3, C++, ESP-IDF v6.1)

One press: logo (5 s), right-to-left wipe, temperature (°C), humidity and battery (12 s), off.
Two separate presses, the second within 1 s of switching on: lamp for 30 s, off.
While the lamp is on, pressing and holding the button for 3 s switches the unit off.

Battery protection:
- The screen lights when the switch-on press is released. A button still down after 3 s shows
  nothing and the chip sleeps; it also sleeps if the button is still down at switch-off.
- A restart caused by a crash, watchdog or low voltage switches straight off.
- A timer cuts the power after 60 s if the firmware hangs.
- An empty cell shows "CHARGE ME" instead of running the lamp.

The screen layout, fonts, panel settings, logo format and flash layout match the supplier's v1.0.1
build, so the supplier's `logo.bin` and BurnStation work with this firmware.
`tools/extract_ui_assets.py` recreates `main/font_data.hpp` from the supplier's `app.bin`.

## Build and flash

The default target is the product board. For an ESP32-C3 dev board, first run
`idf.py menuconfig` > MW-KC01 > "ESP32-C3 development board". Never flash the product
build over a dev board's native USB: it turns the USB pins into the button and PWR_HOLD.

    . ~/esp/v6.1/esp-idf/export.sh
    idf.py build
    idf.py -p /dev/ttyUSB0 flash monitor     # dev board with native USB: /dev/ttyACM0, no log

## Bench wiring (ESP32-C3 dev board)

| Signal | GPIO |
|---|---|
| Display SCLK / MOSI / CS / DC | 4 / 5 / 6 / 7 |
| Display reset | tie to the board's EN/RST pin |
| Display backlight | 3 |
| SHT40 SDA / SCL | 1 / 2 |
| Button | the board's BOOT button (9) |
| Lamp LED | 8 (the on-board LED on many boards) |
| Power-hold (scope or LED, optional) | 10 |

There is no battery divider on the bench, so the battery icon is a fixed 3-segment placeholder.
The dev board cannot cut its own power: after "off", press BOOT to run the cycle again.

## Changing the logo and tagline for a customer

The logo is in its own flash area, so the firmware is not rebuilt. Use the system Python
(`/usr/bin/python3`, has Pillow); the ESP-IDF shell's own Python does not have it.

    # artwork that already includes the tagline
    /usr/bin/python3 tools/make_logo.py company.png -o acme.bin

    # logo plus typed tagline (optional: --background, --text-colour, --glow)
    /usr/bin/python3 tools/make_logo.py company.png --tagline "Their catch-phrase" -o acme.bin

Check `acme.png` (exactly what the screen will show), then:

    tools/flash_logo.sh acme.bin /dev/ttyUSB0

`idf.py flash` always writes the Morwave logo (`assets/logo.bin`, the supplier's artwork), so flash the customer logo **after** it.
As with the firmware, this works only on the bare board through the programming pads.

## Company header on the read-out screen

The logo mark and company name (top left) are stored in `logo.bin` after the boot logo, so they
also change per customer without a rebuild. Run this after `make_logo.py`:

    /usr/bin/python3 tools/make_header.py assets/header.png assets/logo.bin

The artwork needs a transparent background and must show on dark blue. A `logo.bin` without a
header leaves that corner empty.

## Product board

Pin map from `03_Hardware/2026 12 16 - MW-KC01_原理图_20261216.kicad_sch` (also in `main/board.hpp`):

| Signal | GPIO | Signal | GPIO |
|---|---|---|---|
| LCD SCLK / MOSI / CS | 6 / 7 / 10 | SHT40 SDA / SCL | 0 / 1 |
| LCD DC / RST | 4 / 5 | Button (high = pressed) | 18 |
| Backlight PWM | 3 | PWR_HOLD | 19 |
| Battery ADC (VSYS/2) | 2 | Lamp (low = on) | 8 |

Program through J4 (3V3, GND, EN, BOOT, TXD, RXD). With only 3V3 applied there is no VSYS:
the backlight, button and battery reading do not work. To test those, power J3 at battery
voltage and press the button.

Check on the first board: GPIO2 at start-up, picture orientation and colours, backlight level,
lamp current (R13), battery thresholds (`main/logic.hpp`), off current, 3 s hold to switch off.

## Not done yet

Production test mode (FW-09), per-device serial number (PR-02), flash encryption (FW-10).

## Tests (run on the PC)

    cd test && g++ -std=c++20 -I../main host_test.cpp ../main/canvas.cpp -o /tmp/t && cd /tmp && ./t

## Display simulation

    /usr/bin/python3 tools/make_simulation.py --temp 15 --rh 52

Writes `08_Testing/MW-KC01_Display_Simulation.html` (open in a browser) and a `.gif`.

Optional: `08_Testing/customer_brands/brands.json` adds companies to the simulation's pull-down list
(artwork per company; ignored by git). The page with all of them is written to that folder as
`MW-KC01_Display_Simulation_all_companies.html`; the page in `08_Testing/` shows Morwave only.
