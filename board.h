#pragma once

#include <stdint.h>

namespace Board {
// Call once before drawing. A failed startup leaves diagnostics on the LCD
// when available. No peripheral access is needed from the game engine.
bool begin();

// 480 x 272, top-left origin, native RGB565 in PSRAM. The buffer is safe
// to modify again as soon as present() returns.
uint16_t* pixels();
void present();

// Single-finger contact. On release, x and y keep the last valid position.
bool touch(int& x, int& y);
#if SUGAR_RUSH_TESTS
// Read only the GT911 product ID, leaving pending touches alone.
bool touchOnline();
#endif
}  // namespace Board
