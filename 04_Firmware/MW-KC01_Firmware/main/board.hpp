// Everything that depends on the board is in this file.
#pragma once
#include <cstdint>
#include "sdkconfig.h"

namespace board {

constexpr int NC = -1;  // not connected / not yet known

struct Pins {
    int lcd_sclk, lcd_mosi, lcd_cs, lcd_dc, lcd_rst, backlight;
    int i2c_sda, i2c_scl;
    int button, pwr_hold, led, bat_adc;
};

#if CONFIG_MW_BOARD_KC01
// Fill in from the supplier's schematic. Only LED (GPIO8) is known so far.
// BOOT is GPIO9 and is used by the programming jig only.
constexpr Pins pins = {
    .lcd_sclk = NC, .lcd_mosi = NC, .lcd_cs = NC, .lcd_dc = NC, .lcd_rst = NC, .backlight = NC,
    .i2c_sda = NC, .i2c_scl = NC,
    .button = NC, .pwr_hold = NC, .led = 8, .bat_adc = NC,
};
static_assert(pins.lcd_sclk != NC && pins.lcd_mosi != NC && pins.lcd_cs != NC &&
              pins.lcd_dc != NC && pins.lcd_rst != NC && pins.backlight != NC &&
              pins.i2c_sda != NC && pins.i2c_scl != NC && pins.button != NC &&
              pins.pwr_hold != NC && pins.bat_adc != NC,
              "MW-KC01 pin map is incomplete: fill in main/board.hpp from the schematic");
constexpr bool kButtonPressedLevel = true;   // inverted by Q3: pressed reads high
constexpr bool kLedOnLevel = false;          // Q4 high-side P-MOSFET: low = on
#else
// Bench wiring for an ESP32-C3 dev board. The BOOT button acts as the product button.
constexpr Pins pins = {
    .lcd_sclk = 4, .lcd_mosi = 5, .lcd_cs = 6, .lcd_dc = 7, .lcd_rst = NC, .backlight = 3,
    .i2c_sda = 1, .i2c_scl = 2,
    .button = 9, .pwr_hold = 10, .led = 8, .bat_adc = NC,
};
constexpr bool kButtonPressedLevel = false;
constexpr bool kLedOnLevel = false;
#endif

// Display: 1.47" ST7789, 172x320 panel used in landscape
constexpr int kLcdSpiHz = 40 * 1000 * 1000;
constexpr int kLcdGapX = 0;
constexpr int kLcdGapY = 34;
constexpr bool kLcdMirrorX = true;   // swap these two if the picture is upside down
constexpr bool kLcdMirrorY = false;
constexpr int kBacklightPercent = 80;

// Battery: VSYS / 2 (R15/R16)
constexpr int kBatDivider = 2;
constexpr uint32_t kBatSettleMs = 300;  // 1M//1M with 100 nF

}  // namespace board
