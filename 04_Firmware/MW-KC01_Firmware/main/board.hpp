// Everything that depends on the board is in this file.
#pragma once
#include <cstdint>
#include "sdkconfig.h"

namespace board {

constexpr int NC = -1;  // not connected

struct Pins {
    int lcd_sclk, lcd_mosi, lcd_cs, lcd_dc, lcd_rst, backlight;
    int i2c_sda, i2c_scl;
    int button, pwr_hold, led, bat_adc;
};

#if CONFIG_MW_BOARD_KC01
// From 03_Hardware/2026 12 16 - MW-KC01_原理图_20261216.kicad_sch (U4 = ESP32-C3FH4).
// GPIO18/19 are the USB pins: hw:: takes them over as plain GPIO and removes the USB pull-up.
// GPIO9 (BOOT) is used by the programming jig only.
constexpr Pins pins = {
    .lcd_sclk = 6, .lcd_mosi = 7, .lcd_cs = 10, .lcd_dc = 4, .lcd_rst = 5, .backlight = 3,
    .i2c_sda = 0, .i2c_scl = 1,
    .button = 18, .pwr_hold = 19, .led = 8, .bat_adc = 2,
};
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
constexpr int kBacklightPercent = 75;  // as the supplier build

// Battery: VSYS / 2 (R15/R16) on GPIO2
constexpr int kBatDivider = 2;
constexpr uint32_t kBatSettleMs = 300;  // 1M//1M with 100 nF

}  // namespace board
