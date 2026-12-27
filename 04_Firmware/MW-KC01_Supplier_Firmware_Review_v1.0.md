# MW-KC01 supplier firmware review

| Item | Detail |
|---|---|
| Reviewed | `04_Firmware/2026 12 24 MWKC01_Firmware_v1.0.1_20261225/` |
| Compared with | PRD v0.5, schematic review v1.0, BurnStation v1.1.1 documents |
| Date | 27 December 2026 |

**Verdict:** the images are intact and drive the pins shown on the schematic, and the firmware is reported as proven operating. It is **not yet complete against PRD v0.5**, and one behaviour (item 1) should be fixed before production.

**Method and limits:** no source code was delivered, so this is based on the binaries (image checks, strings, disassembly of the application logic). Nothing was run on hardware for this review. Behaviour described below is read from the code and should be confirmed on a board.

## 1. Checked and in order

- Bootloader and app checksums and hashes are valid; the partition table MD5 is valid.
- The four files match the hashes in the supplier's README and the copies in the BurnStation `firmware/` folder.
- Pins match the schematic: LCD (6, 7, 10, 4, 5), backlight 3, SHT40 0/1, battery ADC 2, button 18, PWR_HOLD 19, lamp 8 (low = on).
- SHT40: address 0x44, 12 ms wait after the measure command, both CRC bytes checked. A failed read shows `SENSOR ERR`.
- Logo: separate partition at 0x200000, header and CRC checked, built-in splash if invalid.
- Lamp runs for 20 s. Power-off releases PWR_HOLD.
- No sign that Wi-Fi or Bluetooth is linked in (only the standard error-name strings).

## 2. Cycle as implemented

1. Latch power, start the display in the background.
2. Wait for the button to be released (up to 3 s), then 400 ms for a second press.
3. Read the battery voltage (logged to serial only).
4. Logo for 6 s, then a right-to-left wipe (0.5 s).
5. Read the SHT40, show the result for 5 s.
6. Release PWR_HOLD.

## 3. Findings

### Fix before production

1. **Holding the button turns the lamp on, and can drain the cell.** A button held for more than about 3 s passes the release timeout and is then counted as the second press. The firmware waits up to 3 s more, lights the lamp for 20 s and releases PWR_HOLD. If the button is still held, the hardware stays powered and the processor idles without sleeping. In a pocket or a packed carton this can empty the battery (FR-16).
2. **No battery indicator and no low-battery handling.** The voltage is read and printed, but not used (FR-10 "Must", FW-08).
3. **The sensor is read about 7 s after power-on**, after the logo, with the backlight at 75 %. FR-09 asks for a reading within 200 ms so that self-heating does not raise it. The size of the error has not been measured.
4. **Logo time is 6 s, not 2 s** (FR-03). The full cycle is about 12 s instead of 8 s. Using the PRD's estimated currents, 120 mAh lasts about 29 days instead of 36 (PWR-01 target: about 1 month).
5. **The version number is wrong inside `app.bin`.** The app descriptor says 1.0.0 (compile time 16:13:46); the serial banner says 1.0.1 (17:06:05). The supplier's build record says the descriptor is 1.0.1. The BurnStation reads the descriptor, so its records would show 1.0.0. A clean rebuild should correct it.

### Check or agree

6. **A quick double press may be missed.** Detection starts only once the application is running, so a second press made during boot is not counted. A second press later, while the logo is showing, is ignored (FW-06).
7. **The lamp cannot be switched off early** (PRD 3.2, still TBC).
8. **No production test mode** (FW-09).
9. **Our logo tool does not work with this firmware.** The supplier expects a 20-byte `MLOG` header; `tools/make_logo.py` writes a 12-byte `MWL1` header. A logo made with our tool would be rejected and the built-in splash shown.

## 4. Ask the supplier for

- The source project (ESP-IDF v5.4.5), including `partitions.csv`, `sdkconfig` and the logo tools.
- A build that fixes items 1, 2, 3 and 5, with the logo time set to 2 s.
- Confirmation of which logo is final: the delivered `logo.bin` is the gradient MORWAVE artwork on dark blue, while FR-17 asks for the blue lockup on white.

## 5. Tests on a board

| Test | Expected with this build |
|---|---|
| Hold the button for 30 s, then keep holding; measure current | Lamp lights after a few seconds; current stays well above the off level |
| Double press as fast as possible, 20 times | Count how often the lamp starts |
| Compare the reading with a reference thermometer, from cold and after 10 cycles | Shows the self-heating error |
| Run from a nearly flat cell | No warning on screen |
