// 320x172 frame buffer drawing. No hardware dependencies.
#pragma once
#include <cstdint>
#include "logic.hpp"

namespace canvas {

constexpr int kWidth = 320;
constexpr int kHeight = 172;

// Pixels are stored big-endian RGB565, the order the panel receives them.
void readout(uint16_t* fb, const logic::Reading& reading, const logic::Battery* battery);
void charge_me(uint16_t* fb);
void fill(uint16_t* fb, uint32_t rgb);

}  // namespace canvas
