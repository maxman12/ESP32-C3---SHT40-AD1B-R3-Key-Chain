// Colours and fonts follow the supplier's v1.0.1 build. The two cards are shorter than theirs,
// to leave a header row for the company (top left) and the battery (top right).
#include "canvas.hpp"
#include <algorithm>
#include <cstdio>
#include "font_data.hpp"

namespace canvas {
namespace {

void hline(uint16_t* fb, int y, int x0, int x1, uint16_t c) {
    if (y < 0 || y >= kHeight) return;
    for (int x = std::max(x0, 0); x <= std::min(x1, kWidth - 1); ++x) fb[y * kWidth + x] = c;
}

// Rounded rectangle; both corners are inclusive
void box(uint16_t* fb, int x0, int y0, int x1, int y1, int r, uint16_t c) {
    for (int y = y0; y <= y1; ++y) {
        int dy = 0;
        if (y < y0 + r) dy = y0 + r - y;
        else if (y > y1 - r) dy = y - (y1 - r);
        int inset = 0;
        if (dy) {
            int s = 0;
            while ((s + 1) * (s + 1) <= r * r - dy * dy) ++s;
            inset = r - s;
        }
        hline(fb, y, x0 + inset, x1 - inset, c);
    }
}

// Vertical fade from `top` to a very dark blue
void background(uint16_t* fb, uint16_t top) {
    const int g = (top >> 5) & 63, b = top & 31;
    for (int y = 0; y < kHeight; ++y) {
        const int red = y * -2 / 171 + 2;
        const int green = y * (2 - g) / 171 + g;
        const int blue = y * (2 - b) / 171 + b;
        hline(fb, y, 0, kWidth - 1, static_cast<uint16_t>(red << 11 | green << 5 | blue));
    }
}

void blend(uint16_t* fb, int x, int y, uint16_t colour, int alpha) {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight || alpha == 0) return;
    uint16_t& p = fb[y * kWidth + x];
    if (alpha == 255) {
        p = colour;
        return;
    }
    auto mix = [alpha](int bg, int fg) { return bg + (((fg - bg) * alpha) >> 8); };
    p = static_cast<uint16_t>(mix(p >> 11, colour >> 11) << 11 |
                              mix((p >> 5) & 63, (colour >> 5) & 63) << 5 |
                              mix(p & 31, colour & 31));
}

const font::Glyph* find(const font::Font& f, char c) {
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    for (int i = 0; i < f.count; ++i)
        if (f.glyphs[i].code == c) return &f.glyphs[i];
    return nullptr;
}

int advance(const font::Font& f, char c) {
    if (c == ' ') return f.height / 3;
    const auto* g = find(f, c);
    return g ? g->w : f.height / 4;
}

int width(const font::Font& f, const char* s) {
    int w = 0;
    for (; *s; ++s) w += advance(f, *s);
    return w;
}

// x, y is the top left corner
void text(uint16_t* fb, int x, int y, const font::Font& f, const char* s, uint16_t colour) {
    for (; *s; x += advance(f, *s), ++s) {
        const auto* g = *s == ' ' ? nullptr : find(f, *s);
        if (!g) continue;
        for (int j = 0; j < g->h; ++j)
            for (int i = 0; i < g->w; ++i)
                blend(fb, x + i, y + j, colour, f.alpha[g->offset + j * g->w + i]);
    }
}

void centred(uint16_t* fb, int cx, int y, const font::Font& f, const char* s, uint16_t colour) {
    text(fb, cx - width(f, s) / 2, y, f, s, colour);
}

// Four bars
void battery_icon(uint16_t* fb, int x, int y, const logic::Battery& b) {
    constexpr uint16_t kOutline = 0xDEFB, kGreen = 0x3EC8, kRed = 0xF9A6, kInside = 0x08E4;
    box(fb, x, y, x + 33, y + 17, 3, b.low ? kRed : kOutline);
    box(fb, x + 2, y + 2, x + 31, y + 15, 2, kInside);
    box(fb, x + 34, y + 5, x + 36, y + 12, 1, b.low ? kRed : kOutline);
    for (int i = 0; i < b.segments; ++i)
        box(fb, x + 4 + i * 7, y + 4, x + 8 + i * 7, y + 13, 0, b.low ? kRed : kGreen);
}

// Temperature scale: band i runs from stop i to stop i + 1
constexpr float kStops[] = {-10, 15, 25, 33, 50};
constexpr uint16_t kBands[] = {0x555F, 0x5EF4, 0xFD47, 0xFB09};

// Temperature scale, -10..50 C across x = 22..145
int scale_x(float t) { return 22 + static_cast<int>((t + 10.0f) * 123.0f / 60.0f); }

}  // namespace

void readout(uint16_t* fb, const logic::Reading& r, const logic::Battery* battery,
             const Brand* brand) {
    background(fb, 0x1106);
    constexpr int kHeader = 36;  // rows above the cards
    box(fb, 8, 38, 155, 167, 16, 0x7A23);
    box(fb, 10, 40, 153, 165, 14, 0x18E5);
    box(fb, 164, 38, 311, 167, 16, 0x12EF);
    box(fb, 166, 40, 309, 165, 14, 0x08E4);

    if (brand) {
        const int top = (kHeader - brand->height) / 2 + 1;
        for (int y = 0; y < brand->height; ++y)
            for (int x = 0; x < brand->width; ++x) {
                const int i = y * brand->width + x;
                blend(fb, 10 + x, top + y, brand->colour[i], brand->alpha[i]);
            }
    }

    // Accent colour follows the value
    uint16_t warm = 0x7411, wet = 0x7411;
    if (r.ok) {
        warm = 0xFCE7;  // orange at every temperature
        wet = r.rh < 30 ? 0xFE2B : r.rh > 70 ? 0x7D7F : 0x3E3F;
    }
    constexpr uint16_t kChipText = 0x0883;
    const int value_drop = font::big.height - font::small.height;
    constexpr int kChipY = 44, kValueY = 68, kGaugeY = 146;
    const int chip_text_y = kChipY + 1 + (24 - font::small.height) / 2;
    const int unit_y = kValueY - 3 + value_drop;
    char value[16];

    // Temperature card
    box(fb, 51, kChipY, 113, kChipY + 23, 12, warm);
    centred(fb, 82, chip_text_y, font::small, "TEMP", kChipText);
    if (r.ok) std::snprintf(value, sizeof value, "%.1f", static_cast<double>(r.temp_c));
    else std::snprintf(value, sizeof value, "--.-");
    const int gap = r.ok ? 4 : 0;
    const int tw = width(font::big, value);
    const int tx = 82 - (gap + tw + (r.ok ? width(font::small, "~C") : 0)) / 2;  // '~' = degree
    text(fb, tx, kValueY, font::big, value, warm);
    if (r.ok) {
        text(fb, tx + tw + 4, unit_y, font::small, "~C", warm);
        box(fb, 22, kGaugeY, 145, kGaugeY + 8, 4, 0x2167);
        for (int i = 0; i < 4; ++i)
            box(fb, scale_x(kStops[i]), kGaugeY, scale_x(kStops[i + 1]), kGaugeY + 8, 3, kBands[i]);
        const int x = scale_x(std::clamp(r.temp_c, -10.0f, 50.0f));
        box(fb, x - 2, kGaugeY - 4, x + 2, kGaugeY + 12, 2, 0xFFFF);
    }

    // Humidity card
    box(fb, 207, kChipY, 269, kChipY + 23, 12, wet);  // same size as the TEMP label
    centred(fb, 238, chip_text_y, font::small, "HUM", kChipText);
    if (r.ok) std::snprintf(value, sizeof value, "%.0f", static_cast<double>(r.rh));
    else std::snprintf(value, sizeof value, "--");
    const int rw = width(font::big, value);
    const int hx = 238 - (gap + rw + (r.ok ? width(font::small, "%") : 0)) / 2;
    text(fb, hx, kValueY, font::big, value, wet);
    if (r.ok) {
        text(fb, hx + rw + gap, unit_y, font::small, "%", wet);
        box(fb, 178, kGaugeY, 302, kGaugeY + 8, 4, 0x1967);
        const int bar = static_cast<int>(std::clamp(r.rh, 0.0f, 100.0f) * 124.0f / 100.0f);
        if (bar > 5) box(fb, 178, kGaugeY, 178 + bar, kGaugeY + 8, 4, wet);
        for (int tick = 3100; tick < 12400; tick += 3100) {
            hline(fb, kGaugeY - 2, 178 + tick / 100, 178 + tick / 100, 0x3A8C);
            hline(fb, kGaugeY - 1, 178 + tick / 100, 178 + tick / 100, 0x3A8C);
        }
    } else {
        const int half = (width(font::small, "SENSOR ERR") + 28) / 2;
        box(fb, 160 - half, 138, 160 + half, 162, 12, 0xA964);
        centred(fb, 160, 139 + (24 - font::small.height) / 2, font::small, "SENSOR ERR", 0xFF9D);
    }

    if (battery) battery_icon(fb, 274, 10, *battery);
}

void splash(uint16_t* fb) {
    background(fb, 0x1149);
    for (int y = 168; y < kHeight; ++y) hline(fb, y, 0, kWidth - 1, 0x2B1B);
    centred(fb, 160, 52, font::title, "MW-KC01", 0xF7BF);
    centred(fb, 160, 96, font::small, "TEMP / RH METER", 0x8D5A);
}

void charge_me(uint16_t* fb) {
    background(fb, 0x1106);
    battery_icon(fb, (kWidth - 37) / 2, 56, {1, true, true});
    centred(fb, 160, 96, font::title, "CHARGE ME", 0xF9A6);
}

}  // namespace canvas
