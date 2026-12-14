// MW-KC01: press = logo, wipe, temperature/humidity, off. Double press = lamp.
// The radio is never initialised (FW-01).
#include <atomic>
#include "board.hpp"
#include "canvas.hpp"
#include "display.hpp"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hardware.hpp"
#include "logic.hpp"

namespace {

constexpr uint32_t kLogoMs = 2000;
constexpr uint32_t kReadoutMs = 5000;
constexpr uint32_t kChargeMeMs = 2000;
constexpr uint32_t kLampMs = 20000;
const char* const TAG = "mw";

// Written by the button task, read by the main flow
std::atomic<int> g_presses{1};
std::atomic<bool> g_double{false};
std::atomic<bool> g_window_closed{false};

uint32_t now_ms() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

void sleep_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

void button_task(void*) {
    logic::Button button;
    for (;;) {
        button.update(hw::button_raw(), now_ms());
        g_presses = button.presses();
        g_double = button.double_press();
        g_window_closed = button.window_closed(now_ms());
        sleep_ms(5);
    }
}

// Wait, but return early (true) if this turns out to be a double press
bool wait_or_double(uint32_t until_ms) {
    while (now_ms() < until_ms || !g_window_closed) {
        if (g_double) return true;
        if (now_ms() >= until_ms && hw::button_raw()) break;  // button held down
        sleep_ms(5);
    }
    return g_double;
}

[[noreturn]] void shutdown() {
    hw::lamp(false);
    hw::power_hold(false);  // MW-KC01: power is cut here
    sleep_ms(500);
#if CONFIG_MW_BOARD_KC01
    // Still running: the button is held down. Sleep until the hardware cuts power (FR-16).
    esp_deep_sleep_start();
#else
    // Dev board stays powered: the next press restarts the cycle
    ESP_LOGI(TAG, "off (press BOOT to run again)");
    while (hw::button_raw()) sleep_ms(20);
    while (!hw::button_raw()) sleep_ms(20);
    esp_restart();
#endif
}

[[noreturn]] void lamp_mode() {
    ESP_LOGI(TAG, "lamp");
    display::off();
    hw::lamp(true);
    const int presses = g_presses;
    const uint32_t end = now_ms() + kLampMs;
    while (now_ms() < end && g_presses == presses) sleep_ms(10);  // another press: off early
    shutdown();
}

}  // namespace

extern "C" void app_main() {
    hw::power_hold(true);  // must stay first: the board is only powered while the button is held
    hw::lamp(false);
    hw::button_init();
    xTaskCreate(button_task, "button", 2048, nullptr, 5, nullptr);

    // FR-09: read before the backlight and processor warm the case
    const logic::Reading reading = hw::read_sensor();
    if (!reading.ok) ESP_LOGW(TAG, "sensor read failed");

    display::init();
    uint16_t* fb = display::framebuffer();
    if (!display::load_logo()) canvas::fill(fb, 0xFFFFFF);
    display::show();
    display::backlight(board::kBacklightPercent);

    if (wait_or_double(now_ms() + kLogoMs)) lamp_mode();

    // The divider needs time to settle after power-up (FW-11)
    while (now_ms() < board::kBatSettleMs) sleep_ms(5);
    const auto mv = hw::battery_mv();
    logic::Battery battery{3, false, false};
    if (mv) battery = logic::battery_from_mv(*mv);
    ESP_LOGI(TAG, "T=%.1f RH=%.0f battery=%d mV", reading.temp_c, reading.rh, mv.value_or(-1));

    if (mv && battery.empty) {
        canvas::charge_me(fb);
        display::show();
        sleep_ms(kChargeMeMs);
    } else {
        // Dev board has no divider: a 3-segment placeholder icon is shown
        canvas::readout(fb, reading, &battery);
        display::wipe_in();
        sleep_ms(kReadoutMs);
    }

    display::off();
    shutdown();
}
