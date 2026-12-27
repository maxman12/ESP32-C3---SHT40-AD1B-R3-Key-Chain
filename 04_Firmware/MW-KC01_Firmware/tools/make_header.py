#!/usr/bin/env python3
"""Put a company header (logo mark + name, shown on the read-out screen) into logo.bin.

    make_header.py lockup.png logo.bin

lockup.png has the mark to the left of the company name, on a transparent background, in
colours that show on dark blue. It replaces any header already in logo.bin; the boot logo
is left as it is. Needs Pillow.
"""
import pathlib, struct, sys, zlib
from PIL import Image

MAX_W, MAX_H = 200, 30
BOOT_BYTES = 20 + 320 * 172 * 2  # boot logo record written by make_logo.py

def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    art, out = Image.open(sys.argv[1]).convert("RGBA"), pathlib.Path(sys.argv[2])
    box = art.getchannel("A").getbbox()
    if not box or art.getchannel("A").getextrema()[0] == 255:
        sys.exit("the header artwork needs a transparent background")
    art = art.crop(box)
    s = min(MAX_W / art.width, MAX_H / art.height)
    art = art.resize((round(art.width * s), round(art.height * s)), Image.LANCZOS)

    boot = out.read_bytes()[:BOOT_BYTES]
    if len(boot) != BOOT_BYTES or boot[:4] != b"MLOG":
        sys.exit(f"{out} is not a logo.bin: create it with make_logo.py first")
    raw = art.tobytes()
    pixels = bytearray()
    for r, g, b in zip(raw[0::4], raw[1::4], raw[2::4]):
        pixels += struct.pack("<H", ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))
    body = bytes(pixels) + raw[3::4]  # colours, then one alpha byte per pixel
    head = struct.pack("<4sHHHHII", b"MBRD", 1, art.width, art.height, 2, zlib.crc32(body), 0)
    out.write_bytes(boot + head + body)
    print(f"{out}: header {art.width}x{art.height}, {out.stat().st_size} bytes")

if __name__ == "__main__":
    main()
