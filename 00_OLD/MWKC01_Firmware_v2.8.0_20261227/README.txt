MW-KC01 firmware v2.8.0 - 27 December 2026
Built from MW-KC01_Firmware/ (ESP-IDF v6.1). NOT YET TESTED ON HARDWARE.

Flash EITHER the four files at their offsets, OR the single full file at 0x0.
The full file also overwrites the logo and clears the nvs area.

bootloader.bin                0x0           13392 bytes  SHA256 db08666517ae9d2ed313e8658f68169358e62b61cd5c3325d93540aee213381b
partition.bin                 0x8000         3072 bytes  SHA256 d8dc6a26c35176abb7f37dfa12e1e68fffe838b1f00dc18065b7fcabc9ea8401
app.bin                       0x10000      319440 bytes  SHA256 d912013fdbc3cf196ce9b0804eb36e6fdaf710b1a5b35bbea4f46fa03866c072
logo.bin                      0x200000     125120 bytes  SHA256 57f405db790be1ecb0bf34f899cb6fdc2253badab8f0ab88de8fef76c7df26f3
MW-KC01_v2.8.0_full_0x0.bin   0x0         2222272 bytes  SHA256 bbc57b241d3e69497fcc7302773acf6608d0b8cbf7b8faab0ec24b81413b7d72

Single file (hold BOOT, reset, then):
  esptool --chip esp32c3 -p PORT -b 115200 --before no-reset --after no-reset write-flash 0x0 MW-KC01_v2.8.0_full_0x0.bin

BurnStation: import the four files (not the full file).

Changes from the supplier's v1.0.1
  - Lamp only on two separate presses, the second within 1 s; a held button does not light it
  - Lamp on for 30 s, then off; holding the button 3 s switches it off sooner
  - Temperature/humidity screen stays on for 20 s
  - Battery indicator, four bars; "CHARGE ME" screen on an empty cell
  - Version number correct inside app.bin
  - Morwave logo and name top left, battery top right, shorter temperature/humidity cards
    (the header is stored in logo.bin: flash the logo.bin from this folder, or it stays empty)
  - Humidity card heading reads "HUM" instead of "RH"
  - Boot logo shows for 5 s instead of 6 s
  - TEMP label and temperature reading are orange at every temperature
  - Company name in the header is lightened Morwave blue (#4D5A9D); the mark stays white
Unchanged: boot logo image, right-to-left wipe, colours and fonts
