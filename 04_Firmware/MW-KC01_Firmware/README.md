# MW-KC01 firmware (ESP32-C3, C++, ESP-IDF v6.1)

One press: logo and tagline (2 s), right-to-left wipe, temperature (°C), humidity and battery (5 s), off.
Double press: lamp for 20 s; press again to switch it off early.

## Build and flash (development board)

    . ~/esp/v6.1/esp-idf/export.sh
    idf.py build
    idf.py -p /dev/ttyUSB0 flash monitor     # or /dev/ttyACM0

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

    # logo plus typed tagline (optional: --background, --text-colour)
    /usr/bin/python3 tools/make_logo.py company.png --tagline "Their catch-phrase" -o acme.bin

Check `acme.png` (exactly what the screen will show), then:

    tools/flash_logo.sh acme.bin /dev/ttyUSB0

`idf.py flash` always writes the Morwave logo (`assets/logo.bin`), so flash the customer logo **after** it.
As with the firmware, this works only on the bare board through the programming pads.

## Product board

`main/board.hpp` still needs the pin map from the supplier's schematic. Until then, building with
`idf.py menuconfig` > MW-KC01 > "MW-KC01 product board" stops with an error on purpose.
Also check on the first board: picture orientation and colours, backlight level, battery
thresholds (`main/logic.hpp`), off current, and that a very quick tap still powers it on.

## Not done yet

Production test mode (FW-09), per-device serial number (PR-02), flash encryption (FW-10).

## Tests (run on the PC)

    cd test && g++ -std=c++20 -I../main host_test.cpp ../main/canvas.cpp -o /tmp/t && cd /tmp && ./t
