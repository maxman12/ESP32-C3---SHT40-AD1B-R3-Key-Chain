MW-KC01 firmware v2.14.0 - 27 December 2026
Built from MW-KC01_Firmware/ (ESP-IDF v6.1). NOT YET TESTED ON HARDWARE.

Flash EITHER the four files at their offsets, OR the single full file at 0x0.
The full file also overwrites the logo and clears the nvs area.

bootloader.bin                0x0         13392 bytes  SHA256 db08666517ae9d2ed313e8658f68169358e62b61cd5c3325d93540aee213381b
partition.bin                 0x8000       3072 bytes  SHA256 d8dc6a26c35176abb7f37dfa12e1e68fffe838b1f00dc18065b7fcabc9ea8401
app.bin                       0x10000    322880 bytes  SHA256 f6359a4e90d4b5d96db3531de63041a3f6ac766e5eafa7627c61d6f270f771bc
logo.bin                      0x200000   125120 bytes  SHA256 5d1da90dfdc591150e0a91c174a6f3261b5fc4ed056c6eee807778ce8d45da59
MW-KC01_v2.14.0_full_0x0.bin  0x0       2222272 bytes  SHA256 7932458a1063fef03b3a3f07336e2ab6b0ea7c6cacb5b949b01b3b56874157a9

Single file (hold BOOT, reset, then):
  esptool --chip esp32c3 -p PORT -b 115200 --before no-reset --after no-reset write-flash 0x0 MW-KC01_v2.14.0_full_0x0.bin

BurnStation: import the four files (not the full file).

Changes from the supplier's v1.0.1
  - Lamp only on two separate presses, the second within 1 s
  - Lamp on for 30 s, then off; holding the button 3 s switches it off sooner
  - Screen lights when the switch-on press is released; a button still down after 3 s shows
    nothing and the chip sleeps, as it does if still down at switch-off
  - A restart caused by a crash, watchdog or low voltage switches straight off
  - A timer cuts the power after 60 s if the firmware hangs
  - An empty cell shows "CHARGE ME" instead of running the lamp
  - Temperature/humidity screen stays on for 12 s
  - Temperature scale: blue to 15 C, green to 28 C, red above; no orange band
  - Battery indicator, four bars; "CHARGE ME" screen on an empty cell
  - Version number correct inside app.bin
  - Morwave logo and name top left, battery top right, shorter temperature/humidity cards
    (the header is stored in logo.bin: flash the logo.bin from this folder, or it stays empty)
  - Humidity card heading reads "HUM" instead of "RH"
  - Boot logo shows for 5 s instead of 6 s
  - TEMP label and temperature reading are orange at every temperature
  - Company name and mark in the header are white
Unchanged: boot logo image, right-to-left wipe, colours and fonts
