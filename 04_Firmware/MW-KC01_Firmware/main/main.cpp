// MW-KC01: press = logo, wipe, temperature/humidity/battery, off. Two presses within 1 s = lamp;
// holding the button for 3 s switches the lamp and the unit off.
// A button that stays down never keeps the unit awake.
// The radio is never initialised (FW-01).
#include <atomic>
#include <optional>
#include "board.hpp"
#include "canvas.hpp"
#include "display.hpp"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hardware.hpp"
#include "logic.hpp"

namespace {

constexpr uint32_t kLogoMs = 5000;
constexpr uint32_t kReadoutMs = 12000;
constexpr uint32_t kChargeMeMs = 2000;
constexpr uint32_t kLampMs = 30000;
constexpr uint32_t kStuckMs = 3000;     // switch-on press still down: give up (FR-16)
constexpr uint32_t kMaxOnMs = 60000;    // no normal cycle lasts this long
const char* const TAG = "mw";

// Set by the button task, read by the main flow
std::atomic<bool> g_double{false};
std::atomic<bool> g_released{false};  // the switch-on press has ended

uint32_t now_ms() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

void sleep_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

void button_task(void*) {
    logic::Button button;
    for (;;) {
        button.update(hw::button_raw(), now_ms());
        if (button.released()) g_released = true;
        if (button.double_press()) g_double = true;
        sleep_ms(5);
    }
}

// Wait, but return early (true) on a double press
bool wait_or_double(uint32_t until_ms) {
    while (!g_double && now_ms() < until_ms) sleep_ms(5);
    return g_double;
}

[[noreturn]] void shutdown() {
    hw::lamp(false);
    hw::power_hold(false);  // MW-KC01: power is cut here
    sleep_ms(500);
#if CONFIG_MW_BOARD_KC01
    // Still running: the button is held down. Sleep until the hardware cuts power.
    hw::sleep_until_power_cut();
#else
    // Dev board stays powered: the next press restarts the cycle
    ESP_LOGI(TAG, "off (press BOOT to run again)");
    while (hw::button_raw()) sleep_ms(20);
    while (!hw::button_raw()) sleep_ms(20);
    esp_restart();
#endif
}

// A fault restarts the chip and the power would latch on again, possibly for ever
bool restarted_by_fault() {
    switch (esp_reset_reason()) {
        case ESP_RST_PANIC:
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
        case ESP_RST_BROWNOUT:
        case ESP_RST_PWR_GLITCH:
        case ESP_RST_CPU_LOCKUP:
            return true;
        default:
            return false;
    }
}

#if CONFIG_MW_BOARD_KC01
// Last resort if the firmware hangs: cut the power whatever the other tasks are doing
void arm_power_off() {
    esp_timer_create_args_t args = {};
    args.callback = [](void*) {
        hw::lamp(false);
        hw::power_hold(false);
        hw::sleep_until_power_cut();
    };
    args.name = "power_off";
    esp_timer_handle_t timer;
    ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_once(timer, uint64_t{kMaxOnMs} * 1000));
}
#endif

[[noreturn]] void charge_me_and_off(uint16_t* fb) {
    canvas::charge_me(fb);
    display::show();
    sleep_ms(kChargeMeMs);
    display::off();
    shutdown();
}

[[noreturn]] void lamp_mode() {
    // Never run the lamp from an empty cell. Read with the backlight on, as on the normal path.
    const auto mv = hw::battery_mv();
    if (mv && logic::battery_from_mv(*mv).empty) charge_me_and_off(display::framebuffer());
    ESP_LOGI(TAG, "lamp");
    display::off();
    hw::lamp(true);
    logic::HoldOff hold;
    const uint32_t end = now_ms() + kLampMs;
    while (now_ms() < end && !hold.update(hw::button_raw(), now_ms())) sleep_ms(10);
    shutdown();
}

}  // namespace

extern "C" void app_main() {
    if (restarted_by_fault()) {
        hw::button_init();
        shutdown();
    }
    hw::power_hold(true);  // must stay first: the board is only powered while the button is held
    hw::lamp(false);
    hw::button_init();
#if CONFIG_MW_BOARD_KC01
    arm_power_off();
#endif
    xTaskCreate(button_task, "button", 2048, nullptr, 5, nullptr);
    ESP_LOGI(TAG, "[MW-KC01] firmware v%s", esp_app_get_description()->version);

    display::init();
    uint16_t* fb = display::framebuffer();
    if (!display::load_logo()) canvas::splash(fb);
    display::show();

    // Stay dark while the button is still down from the switch-on press
    while (!g_released && now_ms() < kStuckMs) sleep_ms(5);
    if (!g_released) {
        display::off();
        shutdown();
    }
    display::backlight(board::kBacklightPercent);

    if (wait_or_double(now_ms() + kLogoMs)) lamp_mode();

    // Read after the logo, as the supplier build does. The battery divider has long settled.
    const logic::Reading reading = hw::read_sensor();
    if (!reading.ok) ESP_LOGW(TAG, "sensor read failed");
    const auto mv = hw::battery_mv();
    std::optional<logic::Battery> battery;
    if (mv) battery = logic::battery_from_mv(*mv);
    // Dev board has no divider: show a 3-bar placeholder there
    else if constexpr (board::pins.bat_adc == board::NC) battery = logic::Battery{3, false, false};
    ESP_LOGI(TAG, "T=%.1f RH=%.0f battery=%d mV", reading.temp_c, reading.rh, mv.value_or(-1));

    if (battery && battery->empty) charge_me_and_off(fb);
    canvas::readout(fb, reading, battery ? &*battery : nullptr, display::load_brand());
    display::wipe_in();
    sleep_ms(kReadoutMs);

    display::off();
    shutdown();
}
