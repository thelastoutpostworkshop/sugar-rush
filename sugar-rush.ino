#include "app.h"
#include "board.h"
#if SUGAR_RUSH_TESTS
#include "workshop.h"
#endif

void setup() {
#if SUGAR_RUSH_TESTS
    Serial.setRxBufferSize(1536);
    Serial.setTxBufferSize(1024);
#endif
    Serial.begin(115200);
    const bool ready = Board::begin();
    if (ready) App::begin();
#if SUGAR_RUSH_TESTS
    // Keep diagnostics reachable even when the display or touch chip fails.
    Workshop::begin(ready);
#else
    if (!ready) {
        for (;;) delay(1000);
    }
#endif
}

void loop() {
#if SUGAR_RUSH_TESTS
    Workshop::poll();
    if (!Board::pixels()) {
        delay(2);
        return;
    }
#endif
    App::tick();
}
