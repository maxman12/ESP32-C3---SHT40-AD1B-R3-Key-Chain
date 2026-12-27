#!/usr/bin/env python3
"""Build the display simulation (HTML + GIF) from the firmware's own drawing code.

    python3 tools/make_simulation.py [--temp 32] [--rh 52] [--out ../../08_Testing]

The screens are drawn by main/canvas.cpp compiled for the PC. The timing and button logic
in the HTML mirror main/main.cpp and main/logic.hpp. Needs g++ and Pillow.
"""
import argparse, base64, io, pathlib, subprocess, tempfile
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parents[1]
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
    ms += [20000, 1500]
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
        def draw(temp, bars):
            cmd = [str(exe), str(temp), str(a.rh), str(bars), str(ROOT / "assets/logo.bin")]
            return image(subprocess.run(cmd, check=True, capture_output=True).stdout)
        temps = sorted({*range(-5, 41, 5), a.temp})  # the pull-down list
        screens = {f"{t:g}_{name}": draw(t, n) for t in temps for name, n in
                   (("b4", 4), ("b3", 3), ("b2", 2), ("b1", 1), ("low", 0))}
        screens["empty"] = draw(a.temp, -1)

    logo = image((ROOT / "assets/logo.bin").read_bytes()[20:20 + 320 * 172 * 2])
    html = (ROOT / "tools/simulation_template.html").read_text()
    images = ",".join(f'"{k}":"{url(v)}"' for k, v in {"logo": logo, **screens}.items())
    options = "".join(f'<option value="{t:g}"{" selected" if t == a.temp else ""}>{t:g} °C</option>'
                      for t in temps)
    html = (html.replace("__IMAGES__", "{" + images + "}").replace("__TEMP_OPTIONS__", options)
                .replace("__TEMP__", f"{a.temp:g}").replace("__RH__", f"{a.rh:g}"))
    a.out.mkdir(parents=True, exist_ok=True)
    (a.out / "MW-KC01_Display_Simulation.html").write_text(html)
    gif(a.out / "MW-KC01_Display_Simulation.gif", logo, screens[f"{a.temp:g}_b4"])
    print("wrote", a.out / "MW-KC01_Display_Simulation.html", "and .gif")

if __name__ == "__main__":
    main()
