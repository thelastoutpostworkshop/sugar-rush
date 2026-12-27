#pragma once

namespace App {
    void begin();
    void tick();
#if SUGAR_RUSH_TESTS
    bool storageReady();
    const char* checkControls(unsigned& gestures);
#endif
}
