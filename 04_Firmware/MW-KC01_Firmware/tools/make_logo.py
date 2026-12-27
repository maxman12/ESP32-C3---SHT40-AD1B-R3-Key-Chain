#!/usr/bin/env python3
"""Turn a company logo (and optional tagline) into the logo.bin the device shows.

  Logo that already contains the tagline:
    make_logo.py company.png -o logo.bin
  Separate logo and tagline text:
    make_logo.py company.png --tagline "Our catch-phrase" -o logo.bin

Writes a PNG preview next to the .bin. Needs Pillow.
"""
import argparse, pathlib, struct, zlib
from PIL import Image, ImageChops, ImageColor, ImageDraw, ImageFont

W, H, MARGIN, GAP = 320, 172, 8, 12
TTF = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def trimmed(path, background):
    """Load an image and cut off its empty border (transparent or background-coloured)."""
    im = Image.open(path).convert("RGBA")
    flat = Image.alpha_composite(Image.new("RGBA", im.size, background), im).convert("RGB")
    diff = ImageChops.difference(flat, Image.new("RGB", im.size, background[:3])).convert("L")
    box = diff.point(lambda v: 255 if v > 16 else 0).getbbox()
    if not box:
        raise SystemExit(f"{path}: nothing visible on this background colour")
    return flat.crop(box)

def fit(im, w, h):
    s = min(w / im.width, h / im.height)
    return im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)

def glow(colour):
    """A soft radial glow from the middle of the left edge, gone 2/3 of the way across."""
    rgb = ImageColor.getrgb(colour)[:3]
    bayer = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)  # dither, against banding
    layer = Image.new("RGB", (W, H))
    px = layer.load()
    for y in range(H):
        for x in range(W):
            d = min(1.0, ((x * x + (y - H / 2) ** 2) ** 0.5) / (W * 2 / 3))
            k = 0.45 * (1 - d) ** 1.5
            n = (bayer[(y % 4) * 4 + x % 4] + 0.5) / 16
            px[x, y] = tuple(min(255, int(c * k / s + n) * s) if k else 0 for c, s in zip(rgb, (8, 4, 8)))
    return layer

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("logo")
    g = p.add_mutually_exclusive_group()
    g.add_argument("--tagline", help="catch-phrase as text")
    g.add_argument("--tagline-image", help="catch-phrase as an image")
    p.add_argument("--background", default="white")
    p.add_argument("--text-colour", default="black")
    p.add_argument("--glow", metavar="COLOUR", help="soft glow from the left edge, for dark backgrounds")
    p.add_argument("--font", default=TTF)
    p.add_argument("-o", "--out", default="logo.bin")
    a = p.parse_args()

    bg = ImageColor.getrgb(a.background)[:3] + (255,)
    tag = None
    if a.tagline_image:
        tag = fit(trimmed(a.tagline_image, bg), W - 2 * MARGIN, 40)
    elif a.tagline:
        size = 28
        while True:
            f = ImageFont.truetype(a.font, size)
            x0, y0, x1, y1 = f.getbbox(a.tagline)
            if x1 - x0 <= W - 2 * MARGIN or size <= 10:
                break
            size -= 1
        if x1 - x0 > W - 2 * MARGIN:
            raise SystemExit("tagline is too long for one line")
        tag = Image.new("RGB", (x1 - x0, y1 - y0), bg[:3])
        ImageDraw.Draw(tag).text((-x0, -y0), a.tagline, font=f, fill=a.text_colour)

    room = H - 2 * MARGIN - (tag.height + GAP if tag else 0)
    logo = fit(trimmed(a.logo, bg), W - 2 * MARGIN, room)
    screen = Image.new("RGB", (W, H), bg[:3])
    y = (H - logo.height - (tag.height + GAP if tag else 0)) // 2
    screen.paste(logo, ((W - logo.width) // 2, y))
    if tag:
        screen.paste(tag, ((W - tag.width) // 2, y + logo.height + GAP))

    if a.glow:
        screen = ImageChops.screen(screen, glow(a.glow))

    pixels = bytearray()
    rgb = screen.tobytes()
    for r, g_, b in zip(rgb[0::3], rgb[1::3], rgb[2::3]):
        pixels += struct.pack("<H", ((r & 0xF8) << 8) | ((g_ & 0xFC) << 3) | (b >> 3))
    out = pathlib.Path(a.out)
    # "MLOG" header: version, width, height, format 1 = RGB565 little-endian, CRC-32, reserved
    out.write_bytes(struct.pack("<4sHHHHII", b"MLOG", 1, W, H, 1, zlib.crc32(pixels), 0) + pixels)
    screen.save(out.with_suffix(".png"))
    print(f"wrote {out} ({out.stat().st_size} bytes) and {out.with_suffix('.png')}")

if __name__ == "__main__":
    main()
