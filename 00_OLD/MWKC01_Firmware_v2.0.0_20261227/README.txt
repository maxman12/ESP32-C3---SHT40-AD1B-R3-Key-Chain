MW-KC01 firmware v2.0.0 - 27 December 2026
Built from MW-KC01_Firmware/ (ESP-IDF v6.1). NOT YET TESTED ON HARDWARE.

Flash EITHER the four files at their offsets, OR the single full file at 0x0.
The full file also overwrites the logo and clears the nvs area.

bootloader.bin                0x0           13392 bytes  SHA256 db08666517ae9d2ed313e8658f68169358e62b61cd5c3325d93540aee213381b
partition.bin                 0x8000         3072 bytes  SHA256 d8dc6a26c35176abb7f37dfa12e1e68fffe838b1f00dc18065b7fcabc9ea8401
app.bin                       0x10000      318928 bytes  SHA256 3d6ac8317ff54f4b41af4003ce0d5967e5abed3ce30880e22caefa21083c2e3d
logo.bin                      0x200000     110100 bytes  SHA256 008ba163752b81174be3bed2103ebb978291b87a1d4de0aa3ca875ac2987c5ca
MW-KC01_v2.0.0_full_0x0.bin   0x0         2207252 bytes  SHA256 59d8d34ba37192357c06609563ba2aa44d508d619381aad9afbdf35987a7d5f9

Single file (hold BOOT, reset, then):
  esptool --chip esp32c3 -p PORT -b 115200 --before no-reset --after no-reset write-flash 0x0 MW-KC01_v2.0.0_full_0x0.bin

BurnStation: import the four files (not the full file).

Changes from the supplier's v1.0.1
  - Lamp only on two separate presses, the second within 1 s; a held button does not light it
  - Lamp on for 30 s, then off
  - Battery indicator, four bars; "CHARGE ME" screen on an empty cell
  - Version number correct inside app.bin
Unchanged: logo image and 6 s logo time, right-to-left wipe, temperature/humidity screen, 5 s read-out
