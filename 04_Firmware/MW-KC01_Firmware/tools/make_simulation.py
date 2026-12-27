#!/usr/bin/env python3
"""Build the display simulation (HTML + GIF) from the firmware's own drawing code.

    python3 tools/make_simulation.py [--temp 32] [--rh 52] [--out ../../08_Testing]

The screens are drawn by main/canvas.cpp compiled for the PC. The timing and button logic
in the HTML mirror main/main.cpp and main/logic.hpp. Needs g++ and Pillow.
"""
import argparse, base64, io, json, pathlib, subprocess, sys, tempfile
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parents[1]
HEADER = 38  # rows above the two cards
RENDER = r'''
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "canvas.hpp"
int main(int, char** v) {
    static uint16_t fb[canvas::kWidth * canvas::kHeight];
    const int bars = atoi(v[3]);
    const logic::Battery b{bars == 0 ? 1 : bars, bars == 0, false};  // 0 = low (red)
    // Company header record, straight after the boot logo in logo.bin
    static unsigned char file[1 << 18];
    FILE* f = fopen(v[4], "rb");
    const size_t size = fread(file, 1, sizeof file, f);
    fclose(f);
    constexpr size_t at = 20 + 2 * canvas::kWidth * canvas::kHeight;
    static uint16_t colour[canvas::kBrandMaxWidth * canvas::kBrandMaxHeight];
    canvas::Brand brand{};
    if (size > at + 20 && !memcmp(file + at, "MBRD", 4)) {
        brand.width = file[at + 6] | file[at + 7] << 8;
        brand.height = file[at + 8] | file[at + 9] << 8;
        const size_t n = brand.width * brand.height;
        memcpy(colour, file + at + 20, 2 * n);
        brand.colour = colour;
        brand.alpha = file + at + 20 + 2 * n;
    }
    if (bars < 0) canvas::charge_me(fb);
    else canvas::readout(fb, {true, (float)atof(v[1]), (float)atof(v[2])}, &b,
                         brand.width ? &brand : nullptr);
    fwrite(fb, sizeof(uint16_t), canvas::kWidth * canvas::kHeight, stdout);
}
'''

def image(raw):
    im = Image.new("RGB", (320, 172))
    im.putdata([((v >> 11) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)
                for v in (raw[i] | raw[i + 1] << 8 for i in range(0, len(raw), 2))])
    return im

def url(im):
    buf = io.BytesIO()
    im.save(buf, "PNG")
    return "data:image/png;base64," + base64.b64encode(buf.getvalue()).decode()

def customer_logos(folder, tmp):
    """(key, name, logo.bin) per company in folder/brands.json, built with the production tools."""
    listing = folder / "brands.json"
    if not listing.exists():
        return
    for b in json.loads(listing.read_text()):
        art, out = folder / b["key"], folder / b["key"] / "logo.bin"
        cmd = [sys.executable, str(ROOT / "tools/make_logo.py"), str(art / "splash_art.png"),
               "--background", b["background"], "--text-colour", b["text"], "-o", str(out)]
        if b.get("glow"):
            cmd += ["--glow", b["glow"]]
        if b["tagline"]:
            cmd += ["--tagline", b["tagline"]]
        subprocess.run(cmd, check=True)
        subprocess.run([sys.executable, str(ROOT / "tools/make_header.py"),
                        str(art / "header_art.png"), str(out)], check=True)
        yield b["key"], b["name"], out

def gif(path, logo, screen):
    """One single-press cycle in real time, then a short dark pause."""
    dark = Image.new("RGB", (320, 172), "black")
    frames, ms = [dark, logo], [400, 5000]
    for step in range(1, 21):
        edge = 320 - step * 16
        f = logo.copy()
        f.paste(screen.crop((edge, 0, 320, 172)), (edge, 0))
        frames.append(f)
        ms.append(20)
    frames += [screen, dark]
    ms[-1] = 20
    ms += [12000, 1500]
    big = [f.resize((640, 344), Image.NEAREST) for f in frames]
    big[0].save(path, save_all=True, append_images=big[1:], duration=ms, loop=0)

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--temp", type=float, default=15)
    p.add_argument("--rh", type=float, default=52)
    p.add_argument("--out", type=pathlib.Path, default=ROOT.parents[1] / "08_Testing")
    a = p.parse_args()

    with tempfile.TemporaryDirectory() as tmp:
        exe, src = pathlib.Path(tmp, "render"), pathlib.Path(tmp, "render.cpp")
        src.write_text(RENDER)
        subprocess.run(["g++", "-std=c++20", "-O2", f"-I{ROOT / 'main'}", str(src),
                        str(ROOT / "main/canvas.cpp"), "-o", str(exe)], check=True)
        def draw(temp, bars, logo_bin):
            cmd = [str(exe), str(temp), str(a.rh), str(bars), str(logo_bin)]
            return image(subprocess.run(cmd, check=True, capture_output=True).stdout)
        brands = [("morwave", "Morwave", ROOT / "assets/logo.bin"),
                  *customer_logos(a.out / "customer_brands", tmp)]
        temps = sorted({*range(-5, 41, 5), a.temp})  # the pull-down list
        levels = (("b4", 4), ("b3", 3), ("b2", 2), ("b1", 1), ("low", 0))
        # The header row depends on company and battery, the cards only on temperature
        screens = {}
        for key, _, logo_bin in brands:
            screens[f"logo_{key}"] = image(logo_bin.read_bytes()[20:20 + 320 * 172 * 2])
            for level, n in levels:
                screens[f"head_{key}_{level}"] = draw(a.temp, n, logo_bin).crop((0, 0, 320, HEADER))
        for t in temps:
            screens[f"cards_{t:g}"] = draw(t, 4, brands[0][2]).crop((0, HEADER, 320, 172))
        screens["empty"] = draw(a.temp, -1, brands[0][2])
        whole = draw(a.temp, 4, brands[0][2])

    def page(path, shown):
        """The simulation with the given companies in its pull-down list."""
        used = {k: v for k, v in screens.items()
                if not k.startswith(("logo_", "head_")) or k.split("_")[1] in {key for key, _, _ in shown}}
        html = (ROOT / "tools/simulation_template.html").read_text()
        images = ",".join(f'"{k}":"{url(v)}"' for k, v in used.items())
        options = "".join(f'<option value="{t:g}"{" selected" if t == a.temp else ""}>{t:g} °C</option>'
                          for t in temps)
        names = "".join(f'<option value="{k}">{n}</option>' for k, n, _ in shown)
        path.write_text(html.replace("__IMAGES__", "{" + images + "}").replace("__TEMP_OPTIONS__", options)
                            .replace("__BRAND_OPTIONS__", names)
                            .replace("__TEMP__", f"{a.temp:g}").replace("__RH__", f"{a.rh:g}"))
        print("wrote", path)

    a.out.mkdir(parents=True, exist_ok=True)
    # The page in 08_Testing is published with the repository: Morwave only. Other companies'
    # logos go into customer_brands/, which git ignores.
    page(a.out / "MW-KC01_Display_Simulation.html", brands[:1])
    if len(brands) > 1:
        page(a.out / "customer_brands/MW-KC01_Display_Simulation_all_companies.html", brands)
    gif(a.out / "MW-KC01_Display_Simulation.gif", screens["logo_morwave"], whole)

if __name__ == "__main__":
    main()
