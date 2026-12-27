#include "app.h"
#include "board.h"

void setup() {
    Serial.begin(115200);
    if (!Board::begin()) {
        for (;;) delay(1000);
    }
    App::begin();
}

void loop() {
    App::tick();
}
