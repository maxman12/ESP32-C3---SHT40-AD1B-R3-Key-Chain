// Hardware-independent logic (also built by test/host_test.cpp).
#pragma once
#include <cstddef>
#include <cstdint>

namespace logic {

constexpr uint32_t kDebounceMs = 20;
constexpr uint32_t kDoublePressMs = 400;

// The power-on press counts as press number 1.
class Button {
public:
    void update(bool raw, uint32_t now_ms) {
        if (!started_) {
            started_ = true;
            stable_ = last_raw_ = raw;
            changed_ms_ = now_ms;
            if (!raw) released_ms_ = now_ms;  // tap already over when firmware started
            return;
        }
        if (raw != last_raw_) {
            last_raw_ = raw;
            changed_ms_ = now_ms;
        }
        if (raw != stable_ && now_ms - changed_ms_ >= kDebounceMs) {
            stable_ = raw;
            if (raw) {
                if (presses_ == 1 && now_ms - released_ms_ <= kDoublePressMs) double_ = true;
                ++presses_;
            } else {
                released_ms_ = now_ms;
            }
        }
    }
    bool pressed() const { return stable_; }
    int presses() const { return presses_; }
    bool double_press() const { return double_; }
    // True once a second press can no longer turn this into a double press.
    bool window_closed(uint32_t now_ms) const {
        return presses_ > 1 || (!stable_ && now_ms - released_ms_ > kDoublePressMs);
    }

private:
    bool started_ = false, stable_ = false, last_raw_ = false, double_ = false;
    int presses_ = 1;
    uint32_t changed_ms_ = 0, released_ms_ = 0;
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
