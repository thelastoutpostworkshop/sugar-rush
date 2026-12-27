#include "board.h"
#include "sound.h"

void setup() {
    Serial.begin(115200);
    if (!Board::begin()) {
        for (;;) delay(1000);
    }
    Sound::begin();
}

void loop() {
    delay(10);
}
