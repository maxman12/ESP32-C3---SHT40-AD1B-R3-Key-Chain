// 320x172 frame buffer drawing. No hardware dependencies.
#pragma once
#include <cstdint>
#include "logic.hpp"

namespace canvas {

constexpr int kWidth = 320;
constexpr int kHeight = 172;

// Company header (logo mark and name), loaded from the logo partition
constexpr int kBrandMaxWidth = 200;
constexpr int kBrandMaxHeight = 30;
struct Brand {
    int width, height;
    const uint16_t* colour;  // RGB565
    const uint8_t* alpha;    // 0..255
};

// Pixels are RGB565 in the CPU's byte order; display:: swaps them on the way out.
void readout(uint16_t* fb, const logic::Reading& reading, const logic::Battery* battery,
             const Brand* brand = nullptr);
void splash(uint16_t* fb);  // used when the logo partition is empty or damaged
void charge_me(uint16_t* fb);

}  // namespace canvas
