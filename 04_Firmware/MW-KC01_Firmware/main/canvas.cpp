#include "canvas.hpp"
#include <cstdio>
#include "font_data.hpp"

namespace canvas {
namespace {

constexpr uint32_t kWhite = 0xFFFFFF;
constexpr uint32_t kNavy = 0x04042C;  // Morwave blue
constexpr uint32_t kRed = 0xD01818;

uint16_t pack(int r, int g, int b) {
    const uint16_t v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    return static_cast<uint16_t>((v >> 8) | (v << 8));
}

// alpha 0..15, drawn over white
void plot(uint16_t* fb, int x, int y, uint32_t rgb, int alpha) {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight || alpha == 0) return;
    auto mix = [alpha](int c) { return 255 + (c - 255) * alpha / 15; };
    fb[y * kWidth + x] = pack(mix((rgb >> 16) & 0xFF), mix((rgb >> 8) & 0xFF), mix(rgb & 0xFF));
}

void rect(uint16_t* fb, int x, int y, int w, int h, uint32_t rgb) {
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) plot(fb, x + i, y + j, rgb, 15);
}

const font::Glyph* find(const font::Font& f, char c) {
    for (int i = 0; i < f.count; ++i)
        if (f.glyphs[i].code == c) return &f.glyphs[i];
    return nullptr;
}

int text_width(const font::Font& f, const char* s) {
    int w = 0;
    for (; *s; ++s)
        if (const auto* g = find(f, *s)) w += g->advance;
    return w;
}

// y is the baseline
int text(uint16_t* fb, const font::Font& f, int x, int y, const char* s, uint32_t rgb) {
    for (; *s; ++s) {
        const auto* g = find(f, *s);
        if (!g) continue;
        for (int j = 0; j < g->h; ++j) {
            for (int i = 0; i < g->w; ++i) {
                const int n = j * g->w + i;
                const uint8_t byte = f.bits[g->offset + n / 2];
                plot(fb, x + g->x + i, y + g->y + j, rgb, (n & 1) ? (byte & 0x0F) : (byte >> 4));
            }
        }
        x += g->advance;
    }
    return x;
}

void battery_icon(uint16_t* fb, int x, int y, const logic::Battery& b) {
    const uint32_t c = b.low ? kRed : kNavy;
    rect(fb, x, y, 38, 2, c);
    rect(fb, x, y + 16, 38, 2, c);
    rect(fb, x, y, 2, 18, c);
    rect(fb, x + 36, y, 2, 18, c);
    rect(fb, x + 38, y + 5, 3, 8, c);
    for (int i = 0; i < b.segments; ++i) rect(fb, x + 4 + i * 8, y + 4, 6, 10, c);
}

// value centred with its unit on one line
void value_line(uint16_t* fb, int baseline, const char* value, const char* unit) {
    const int w = text_width(font::big, value) + 8 + text_width(font::unit, unit);
    const int x = text(fb, font::big, (kWidth - w) / 2, baseline, value, kNavy);
    text(fb, font::unit, x + 8, baseline, unit, kNavy);
}

void centred(uint16_t* fb, const font::Font& f, int baseline, const char* s, uint32_t rgb) {
    text(fb, f, (kWidth - text_width(f, s)) / 2, baseline, s, rgb);
}

}  // namespace

void fill(uint16_t* fb, uint32_t rgb) {
    const uint16_t c = pack((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
    for (int i = 0; i < kWidth * kHeight; ++i) fb[i] = c;
}

void readout(uint16_t* fb, const logic::Reading& r, const logic::Battery* battery) {
    fill(fb, kWhite);
    char t[12] = "--.-", h[8] = "--";
    if (r.ok) {
        std::snprintf(t, sizeof t, "%.1f", static_cast<double>(r.temp_c));
        std::snprintf(h, sizeof h, "%.0f", static_cast<double>(r.rh));
    }
    if (battery) battery_icon(fb, kWidth - 53, 8, *battery);
    value_line(fb, 92, t, "~C");  // '~' is the degree sign
    value_line(fb, 160, h, "%RH");
}

void charge_me(uint16_t* fb) {
    fill(fb, kWhite);
    battery_icon(fb, (kWidth - 41) / 2, 55, {1, true, true});
    centred(fb, font::unit, 125, "CHARGE ME", kRed);
}

}  // namespace canvas
