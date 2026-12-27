#pragma once

namespace App {
    void begin();
    void tick();
#if SUGAR_RUSH_TESTS
    bool storageReady();
    // Runs the map, level preview, board and results controls in a separate
    // session. Uses no live touch, sound or persistent preferences.
    const char* checkControls(unsigned& gestures);
#endif
}
