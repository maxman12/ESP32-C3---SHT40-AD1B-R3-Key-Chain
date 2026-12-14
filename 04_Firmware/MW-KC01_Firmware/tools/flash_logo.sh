#!/bin/sh
# Write only the logo partition (no firmware rebuild).
# Usage: tools/flash_logo.sh logo.bin [/dev/ttyUSB0]
# Run `. ~/esp/v6.1/esp-idf/export.sh` first.
set -eu
[ $# -ge 1 ] || { echo "usage: $0 logo.bin [port]" >&2; exit 1; }
esptool --chip esp32c3 ${2:+-p "$2"} write-flash 0x210000 "$1"
