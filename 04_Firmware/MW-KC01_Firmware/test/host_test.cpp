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

// Lamp on at t = 0; returns when the hold switches off, or 0 if it never does
static uint32_t hold_off(std::vector<std::pair<uint32_t, uint32_t>> presses) {
    logic::HoldOff h;
    for (uint32_t t = 0; t < 30000; t += 10) {
        bool raw = false;
        for (auto [from, to] : presses) raw |= t >= from && t < to;
        if (h.update(raw, t)) return t;
    }
    return 0;
}

int main() {
    assert(hold_off({{5000, 9000}}) == 8000);              // held 3 s
    assert(hold_off({{5000, 7900}}) == 0);                 // released too soon
    assert(hold_off({{5000, 7000}, {7500, 9500}}) == 0);   // two short holds do not add up
    assert(hold_off({{0, 10000}}) == 0);                   // second lamp press still held
    assert(hold_off({{0, 500}, {1000, 6000}}) == 4000);    // released, then held
    assert(!run({{0, 100}}).double_press());
    assert(run({{0, 100}, {250, 350}}).double_press());
    assert(run({{150, 250}}).double_press());              // first tap over before start-up
    assert(run({{0, 100}, {995, 1100}}).double_press());   // second press just inside 1 s
    assert(!run({{0, 100}, {1005, 1100}}).double_press()); // just outside
    assert(!run({{0, 100}, {200, 210}}).double_press());   // bounce
    assert(!run({{0, 300}}).double_press());
    assert(!run({{0, 1999}}).double_press());              // held button: never the lamp
    assert(!run({{0, 1999}}).released());                  // still held: screen stays dark
    assert(run({{0, 100}}).released());
    assert(run({}).released());                            // tap over before start-up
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
    // the TEMP label and the temperature digits are orange at every temperature
    for (float t : {-20.0f, 5.0f, 15.0f, 28.0f, 60.0f}) {
        canvas::readout(fb.data(), {true, t, 52}, nullptr);
        int digits = 0;
        for (int y = 70; y < 130; ++y)
            for (int x = 12; x < 152; ++x) digits += fb[y * canvas::kWidth + x] == 0xFCE7;
        assert(digits > 100);
        assert(fb[50 * canvas::kWidth + 56] == 0xFCE7);
    }
    const logic::Battery low{1, true, false};
    canvas::readout(fb.data(), {true, 32.0f, 52}, &low);
    save("readout_low.ppm", fb);
    canvas::readout(fb.data(), {false, 0, 0}, nullptr);
    // header pixels are drawn top left, and nowhere near the cards
    const uint16_t white[4] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
    const uint8_t solid[4] = {255, 255, 255, 255};
    const canvas::Brand brand{2, 2, white, solid};
    std::vector<uint16_t> with(fb.size());
    canvas::readout(with.data(), {false, 0, 0}, nullptr, &brand);
    int changed = 0;
    for (size_t i = 0; i < fb.size(); ++i)
        if (with[i] != fb[i]) {
            assert(i % canvas::kWidth < 160 && i / canvas::kWidth < 38);
            ++changed;
        }
    assert(changed == 4);
    save("readout_error.ppm", fb);
    canvas::charge_me(fb.data());
    save("charge_me.ppm", fb);
    canvas::splash(fb.data());
    save("splash.ppm", fb);
    std::puts("all tests passed");
}
