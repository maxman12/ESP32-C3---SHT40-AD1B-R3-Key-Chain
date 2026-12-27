// Runs on the PC:  g++ -std=c++20 -I../main host_test.cpp ../main/canvas.cpp -o t && ./t
#include <cassert>
#include <cstdio>
#include <vector>
#include "canvas.hpp"
#include "logic.hpp"

static void save(const char* name, const std::vector<uint16_t>& fb) {
    FILE* f = std::fopen(name, "wb");
    std::fprintf(f, "P6 %d %d 255\n", canvas::kWidth, canvas::kHeight);
    for (uint16_t v : fb) {
        std::fputc((v >> 11) * 255 / 31, f);
        std::fputc(((v >> 5) & 63) * 255 / 63, f);
        std::fputc((v & 31) * 255 / 31, f);
    }
    std::fclose(f);
}

// times in ms; raw level is "pressed" inside any [from, to) pair
static logic::Button run(std::vector<std::pair<uint32_t, uint32_t>> presses) {
    logic::Button b;
    for (uint32_t t = 0; t < 2000; t += 5) {
        bool raw = false;
        for (auto [from, to] : presses) raw |= t >= from && t < to;
        b.update(raw, t);
    }
    return b;
}

int main() {
    assert(!run({{0, 100}}).double_press());
    assert(run({{0, 100}, {250, 350}}).double_press());
    assert(run({{150, 250}}).double_press());              // first tap over before start-up
    assert(run({{0, 100}, {995, 1100}}).double_press());   // second press just inside 1 s
    assert(!run({{0, 100}, {1005, 1100}}).double_press()); // just outside
    assert(!run({{0, 100}, {200, 210}}).double_press());   // bounce
    assert(!run({{0, 300}}).double_press());
    assert(!run({{0, 1999}}).double_press());              // held button: never the lamp
    assert(!run({{0, 3500}, {3600, 3700}}).double_press());

    // Sensirion datasheet CRC example
    const uint8_t beef[] = {0xBE, 0xEF};
    assert(logic::crc8(beef, 2) == 0x92);
    uint8_t d[6] = {0x66, 0x66, 0, 0x80, 0x00, 0};
    d[2] = logic::crc8(d, 2);
    d[5] = logic::crc8(d + 3, 2);
    const auto r = logic::decode_sht4x(d);
    assert(r.ok && r.temp_c > 24.9f && r.temp_c < 25.1f && r.rh > 56.4f && r.rh < 56.6f);
    d[5] ^= 1;
    assert(!logic::decode_sht4x(d).ok);

    assert(logic::battery_from_mv(4200).segments == 4);
    assert(logic::battery_from_mv(3500).low && !logic::battery_from_mv(3500).empty);
    assert(logic::battery_from_mv(3200).empty);

    std::vector<uint16_t> fb(canvas::kWidth * canvas::kHeight);
    for (int bars = 1; bars <= 4; ++bars) {
        const logic::Battery b{bars, false, false};
        canvas::readout(fb.data(), {true, 32.0f, 52}, &b);
        char name[32];
        std::snprintf(name, sizeof name, "readout_%d.ppm", bars);
        save(name, fb);
    }
    const logic::Battery low{1, true, false};
    canvas::readout(fb.data(), {true, 32.0f, 52}, &low);
    save("readout_low.ppm", fb);
    canvas::readout(fb.data(), {false, 0, 0}, nullptr);
    save("readout_error.ppm", fb);
    canvas::charge_me(fb.data());
    save("charge_me.ppm", fb);
    canvas::splash(fb.data());
    save("splash.ppm", fb);
    std::puts("all tests passed");
}
