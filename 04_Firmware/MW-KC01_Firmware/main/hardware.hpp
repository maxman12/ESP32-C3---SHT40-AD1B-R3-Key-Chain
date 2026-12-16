// Power latch, lamp, button, sensor and battery.
#pragma once
#include <optional>
#include "logic.hpp"

namespace hw {

void power_hold(bool on);
[[noreturn]] void sleep_until_power_cut();  // for a button still held after power_hold(false)
void lamp(bool on);
void button_init();
bool button_raw();
logic::Reading read_sensor();
std::optional<int> battery_mv();  // empty when the board has no battery sense

}  // namespace hw
