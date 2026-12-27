#include "hardware.hpp"
#include "board.hpp"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace hw {
namespace {

// Set the level before enabling the output so the pin never glitches
void output(int pin, bool level) {
    if (pin == board::NC) return;
    const auto p = static_cast<gpio_num_t>(pin);
    gpio_set_level(p, level);
    gpio_set_direction(p, GPIO_MODE_OUTPUT);
    gpio_set_level(p, level);
    // GPIO19 (PWR_HOLD) has the USB D+ pull-up on from reset; it would hold the power on
    gpio_pullup_dis(p);
}

}  // namespace

void power_hold(bool on) { output(board::pins.pwr_hold, on); }

void lamp(bool on);

void sleep_until_power_cut() {
    // A held button keeps the board powered, so backlight and lamp must stay off too.
    // PWR_HOLD stays low, so the pin cannot fall back to its USB pull-up.
    output(board::pins.backlight, false);
    lamp(false);
    for (int pin : {board::pins.pwr_hold, board::pins.backlight, board::pins.led})
        gpio_hold_en(static_cast<gpio_num_t>(pin));
    gpio_deep_sleep_hold_en();
    esp_deep_sleep_start();
}

void lamp(bool on) { output(board::pins.led, on == board::kLedOnLevel); }

void button_init() {
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = 1ULL << board::pins.button;
    cfg.mode = GPIO_MODE_INPUT;
    // MW-KC01 has its own pull-up (R7); the dev board button needs one.
    // On GPIO18 this call also disconnects the USB function.
    cfg.pull_up_en = board::kButtonPressedLevel ? GPIO_PULLUP_DISABLE : GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));
}

bool button_raw() {
    return gpio_get_level(static_cast<gpio_num_t>(board::pins.button)) == board::kButtonPressedLevel;
}

logic::Reading read_sensor() {
    constexpr logic::Reading failed = {false, 0, 0};
    i2c_master_bus_config_t bus_cfg = {};
    bus_cfg.i2c_port = I2C_NUM_0;
    bus_cfg.sda_io_num = static_cast<gpio_num_t>(board::pins.i2c_sda);
    bus_cfg.scl_io_num = static_cast<gpio_num_t>(board::pins.i2c_scl);
    bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_cfg.glitch_ignore_cnt = 7;
    bus_cfg.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus;
    if (i2c_new_master_bus(&bus_cfg, &bus) != ESP_OK) return failed;

    i2c_device_config_t dev_cfg = {};
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = 0x44;  // SHT40-AD1B
    dev_cfg.scl_speed_hz = 100000;
    i2c_master_dev_handle_t dev;
    if (i2c_master_bus_add_device(bus, &dev_cfg, &dev) != ESP_OK) return failed;

    const uint8_t measure_high_precision = 0xFD;
    uint8_t data[6] = {};
    if (i2c_master_transmit(dev, &measure_high_precision, 1, 20) != ESP_OK) return failed;
    vTaskDelay(pdMS_TO_TICKS(12));
    if (i2c_master_receive(dev, data, sizeof data, 20) != ESP_OK) return failed;
    return logic::decode_sht4x(data);
}

std::optional<int> battery_mv() {
    if constexpr (board::pins.bat_adc == board::NC) return std::nullopt;

    adc_unit_t unit;
    adc_channel_t channel;
    if (adc_oneshot_io_to_channel(board::pins.bat_adc, &unit, &channel) != ESP_OK) return std::nullopt;
    adc_oneshot_unit_init_cfg_t unit_cfg = {};
    unit_cfg.unit_id = unit;
    adc_oneshot_unit_handle_t adc;
    if (adc_oneshot_new_unit(&unit_cfg, &adc) != ESP_OK) return std::nullopt;
    adc_oneshot_chan_cfg_t chan_cfg = {};
    chan_cfg.atten = ADC_ATTEN_DB_12;
    chan_cfg.bitwidth = ADC_BITWIDTH_DEFAULT;
    adc_cali_curve_fitting_config_t cali_cfg = {};
    cali_cfg.unit_id = unit;
    cali_cfg.chan = channel;
    cali_cfg.atten = ADC_ATTEN_DB_12;
    cali_cfg.bitwidth = ADC_BITWIDTH_DEFAULT;
    adc_cali_handle_t cali;
    if (adc_oneshot_config_channel(adc, channel, &chan_cfg) != ESP_OK ||
        adc_cali_create_scheme_curve_fitting(&cali_cfg, &cali) != ESP_OK)
        return std::nullopt;

    int sum = 0;
    constexpr int kSamples = 16;
    for (int i = 0; i < kSamples; ++i) {
        int raw = 0, mv = 0;
        if (adc_oneshot_read(adc, channel, &raw) != ESP_OK ||
            adc_cali_raw_to_voltage(cali, raw, &mv) != ESP_OK)
            return std::nullopt;
        sum += mv;
    }
    return sum / kSamples * board::kBatDivider;
}

}  // namespace hw
