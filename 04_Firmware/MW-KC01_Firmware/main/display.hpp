#pragma once
#include <cstdint>

namespace display {

uint16_t* framebuffer();
void init();
bool load_logo();       // logo partition -> frame buffer
void show();            // whole frame buffer to the panel
void wipe_in();         // reveal the frame buffer from right to left over what is on screen
void backlight(int percent);
void off();

}  // namespace display
