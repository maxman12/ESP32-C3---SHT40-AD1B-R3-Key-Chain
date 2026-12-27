// Hardware-independent logic (also built by test/host_test.cpp).
#pragma once
#include <cstddef>
#include <cstdint>

namespace logic {

constexpr uint32_t kDebounceMs = 20;
constexpr uint32_t kDoublePressMs = 1000;
constexpr uint32_t kHoldOffMs = 3000;

// Detects the lamp gesture. The press that powered the device on is press 1, at time 0.
// The lamp needs a release and then a second press that starts within kDoublePressMs,
// so a button that is simply held down never counts.
class Button {
public:
    void update(bool raw, uint32_t now_ms) {
        if (!started_) {
            started_ = true;
            stable_ = last_raw_ = raw;  // raw is false if the tap was over before start-up
            return;
        }
        if (raw != last_raw_) {
            last_raw_ = raw;
            changed_ms_ = now_ms;
        }
        if (raw != stable_ && now_ms - changed_ms_ >= kDebounceMs) {
            stable_ = raw;
            if (raw && changed_ms_ <= kDoublePressMs) double_ = true;
        }
    }
    bool double_press() const { return double_; }
    bool released() const { return started_ && !stable_; }

private:
    bool started_ = false, stable_ = false, last_raw_ = false, double_ = false;
    uint32_t changed_ms_ = 0;
};

// Detects "press and hold to switch off" while the lamp is on. Only a press that starts
// after a release counts, so keeping the second press of the lamp gesture down does nothing.
class HoldOff {
public:
    // Call repeatedly from the moment the lamp comes on. True once held for kHoldOffMs.
    bool update(bool raw, uint32_t now_ms) {
        if (!started_) {
            started_ = true;
            last_high_ms_ = now_ms;
        }
        if (raw) {
            last_high_ms_ = now_ms;
            if (released_ && !timing_) {
                timing_ = true;
                press_ms_ = now_ms;
            }
        } else if (now_ms - last_high_ms_ >= kDebounceMs) {
            released_ = true;
            timing_ = false;
        }
        return raw && timing_ && now_ms - press_ms_ >= kHoldOffMs;
    }

private:
    bool started_ = false, released_ = false, timing_ = false;
    uint32_t press_ms_ = 0, last_high_ms_ = 0;
};

struct Battery {
    int segments;  // 1..4
    bool low;      // below about 15 %: icon turns red
    bool empty;    // show "charge me" and switch off
};

// LiPo resting-voltage thresholds. Calibrate on the prototype with backlight on (FW-11).
constexpr Battery battery_from_mv(int mv) {
    if (mv < 3300) return {1, true, true};
    if (mv < 3620) return {1, true, false};
    if (mv < 3730) return {1, false, false};
    if (mv < 3820) return {2, false, false};
    if (mv < 3950) return {3, false, false};
    return {4, false, false};
}

// SHT4x CRC-8: polynomial 0x31, initial value 0xFF
constexpr uint8_t crc8(const uint8_t* data, size_t len) {
    uint8_t crc = 0xFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
    }
    return crc;
}

struct Reading {
    bool ok;
    float temp_c;
    float rh;
};

constexpr Reading decode_sht4x(const uint8_t (&d)[6]) {
    if (crc8(d, 2) != d[2] || crc8(d + 3, 2) != d[5]) return {false, 0, 0};
    const float t = -45.0f + 175.0f * ((d[0] << 8) | d[1]) / 65535.0f;
    float h = -6.0f + 125.0f * ((d[3] << 8) | d[4]) / 65535.0f;
    h = h < 0 ? 0 : (h > 100 ? 100 : h);
    return {true, t, h};
}

}  // namespace logic
