// 320x172 frame buffer drawing. No hardware dependencies.
#pragma once
#include <cstdint>
#include "logic.hpp"

namespace canvas {

constexpr int kWidth = 320;
constexpr int kHeight = 172;

// Pixels are RGB565 in the CPU's byte order; display:: swaps them on the way out.
void readout(uint16_t* fb, const logic::Reading& reading, const logic::Battery* battery);
void splash(uint16_t* fb);  // used when the logo partition is empty or damaged
void charge_me(uint16_t* fb);

}  // namespace canvas
