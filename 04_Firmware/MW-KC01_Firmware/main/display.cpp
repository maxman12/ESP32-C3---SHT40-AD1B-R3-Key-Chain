#include "display.hpp"
#include <algorithm>
#include <cstring>
#include "board.hpp"
#include "canvas.hpp"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "font_data.hpp"
#include "esp_rom_crc.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

namespace display {
namespace {

using canvas::kHeight;
using canvas::kWidth;
constexpr int kStrip = 16;          // transfer and wipe step, pixels
constexpr uint32_t kWipeMs = 400;   // FR-04: at most 500 ms

uint16_t fb[kWidth * kHeight];
uint16_t brand_colour[canvas::kBrandMaxWidth * canvas::kBrandMaxHeight];
uint8_t brand_alpha[canvas::kBrandMaxWidth * canvas::kBrandMaxHeight];
canvas::Brand brand;
DMA_ATTR uint16_t strip[kStrip * kHeight];
esp_lcd_panel_io_handle_t io;
esp_lcd_panel_handle_t panel;
SemaphoreHandle_t done;

bool on_done(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(done, &woken);
    return woken == pdTRUE;
}

void draw(int x0, int y0, int x1, int y1, const void* data) {
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, x0, y0, x1, y1, data));
    xSemaphoreTake(done, portMAX_DELAY);
}

// Send one column strip; the panel wants the two bytes of each pixel swapped
void draw_strip(int x0, int x1) {
    const int w = x1 - x0;
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < w; ++x) strip[y * w + x] = __builtin_bswap16(fb[y * kWidth + x0 + x]);
    draw(x0, 0, x1, kHeight, strip);
}

void command(int cmd, const void* data, size_t len) {
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(io, cmd, data, len));
}

void command(int cmd, uint8_t value) { command(cmd, &value, 1); }

// Porch, power and gamma settings of the supplier build, so colours look the same
void tune_panel() {
    using namespace panel_tables;
    command(0xB2, porch, sizeof porch);
    command(0xB7, 0x35);
    command(0xBB, 0x19);
    command(0xC0, 0x2C);
    command(0xC2, 0x01);
    command(0xC3, 0x12);
    command(0xC4, 0x20);
    command(0xC6, 0x0F);
    command(0xD0, power, sizeof power);
    command(0xE0, gamma_pos, sizeof gamma_pos);
    command(0xE1, gamma_neg, sizeof gamma_neg);
}

}  // namespace

uint16_t* framebuffer() { return fb; }

void init() {
    done = xSemaphoreCreateBinary();

    // Backlight first, at zero, so nothing flashes during start-up
    ledc_timer_config_t timer = {};
    timer.speed_mode = LEDC_LOW_SPEED_MODE;
    timer.duty_resolution = LEDC_TIMER_10_BIT;
    timer.timer_num = LEDC_TIMER_0;
    timer.freq_hz = 5000;
    timer.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    ledc_channel_config_t ch = {};
    ch.gpio_num = board::pins.backlight;
    ch.speed_mode = LEDC_LOW_SPEED_MODE;
    ch.channel = LEDC_CHANNEL_0;
    ch.timer_sel = LEDC_TIMER_0;
    ESP_ERROR_CHECK(ledc_channel_config(&ch));

    spi_bus_config_t bus = {};
    bus.sclk_io_num = board::pins.lcd_sclk;
    bus.mosi_io_num = board::pins.lcd_mosi;
    bus.miso_io_num = -1;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = sizeof strip;
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_spi_config_t io_cfg = {};
    io_cfg.cs_gpio_num = static_cast<gpio_num_t>(board::pins.lcd_cs);
    io_cfg.dc_gpio_num = static_cast<gpio_num_t>(board::pins.lcd_dc);
    io_cfg.spi_mode = 0;
    io_cfg.pclk_hz = board::kLcdSpiHz;
    io_cfg.trans_queue_depth = 4;
    io_cfg.on_color_trans_done = on_done;
    io_cfg.lcd_cmd_bits = 8;
    io_cfg.lcd_param_bits = 8;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_cfg, &io));

    esp_lcd_panel_dev_config_t dev = {};
    dev.reset_gpio_num = static_cast<gpio_num_t>(board::pins.lcd_rst);
    dev.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    dev.bits_per_pixel = 16;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &dev, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    tune_panel();
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));  // IPS
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, true));       // landscape
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, board::kLcdMirrorX, board::kLcdMirrorY));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, board::kLcdGapX, board::kLcdGapY));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
}

namespace {

// Each record in the logo partition starts with this
struct Header {
    char magic[4];
    uint16_t version, width, height, format;
    uint32_t crc, reserved;
};
static_assert(sizeof(Header) == 20);

}  // namespace

// Boot logo: "MLOG" header, then little-endian RGB565 (the supplier's format)
bool load_logo() {
    Header h;
    const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                        ESP_PARTITION_SUBTYPE_ANY, "logo");
    const bool ok = p && esp_partition_read(p, 0, &h, sizeof h) == ESP_OK &&
                    std::memcmp(h.magic, "MLOG", 4) == 0 && h.version == 1 && h.format == 1 &&
                    h.width == kWidth && h.height == kHeight &&
                    esp_partition_read(p, sizeof h, fb, sizeof fb) == ESP_OK &&
                    esp_rom_crc32_le(0, reinterpret_cast<const uint8_t*>(fb), sizeof fb) == h.crc;
    if (!ok) ESP_LOGE("display", "logo partition is empty or damaged");
    return ok;
}

// Company header: "MBRD" header, RGB565 colours, then alpha (tools/make_header.py)
const canvas::Brand* load_brand() {
    constexpr size_t kOffset = sizeof(Header) + sizeof fb;
    Header h;
    const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                        ESP_PARTITION_SUBTYPE_ANY, "logo");
    if (!p || esp_partition_read(p, kOffset, &h, sizeof h) != ESP_OK ||
        std::memcmp(h.magic, "MBRD", 4) != 0 || h.version != 1 || h.format != 2 || h.width == 0 ||
        h.width > canvas::kBrandMaxWidth || h.height == 0 || h.height > canvas::kBrandMaxHeight)
        return nullptr;
    const size_t n = static_cast<size_t>(h.width) * h.height;
    const size_t colours = kOffset + sizeof h;
    if (esp_partition_read(p, colours, brand_colour, 2 * n) != ESP_OK ||
        esp_partition_read(p, colours + 2 * n, brand_alpha, n) != ESP_OK)
        return nullptr;
    uint32_t crc = esp_rom_crc32_le(0, reinterpret_cast<const uint8_t*>(brand_colour), 2 * n);
    if (esp_rom_crc32_le(crc, brand_alpha, n) != h.crc) return nullptr;
    brand = {h.width, h.height, brand_colour, brand_alpha};
    return &brand;
}

void show() {
    for (int x = 0; x < kWidth; x += kStrip) draw_strip(x, std::min(x + kStrip, kWidth));
}

void wipe_in() {
    const int64_t start = esp_timer_get_time();
    int edge = kWidth;
    while (edge > 0) {
        const int x0 = std::max(0, edge - kStrip);
        draw_strip(x0, edge);
        edge = x0;
        const int64_t due = start + int64_t{kWipeMs} * 1000 * (kWidth - edge) / kWidth;
        const int64_t wait_ms = (due - esp_timer_get_time()) / 1000;
        if (wait_ms > 0) vTaskDelay(pdMS_TO_TICKS(wait_ms));
    }
}

void backlight(int percent) {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 1023 * percent / 100);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void off() {
    backlight(0);
    esp_lcd_panel_disp_on_off(panel, false);
    esp_lcd_panel_disp_sleep(panel, true);
}

}  // namespace display
