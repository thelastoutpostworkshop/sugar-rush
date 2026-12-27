#pragma once
#include "engine.h"

enum class Page { Title, Guide, Play, Pause, Result };

struct Screen {
    Page page = Page::Title;
    unsigned level = 1, unlocked = 1, best = 0;
    int selected = -1;
    bool muted = false, audio = false;
    uint32_t phaseStart = 0, lastInput = 0;
};

// All timing uses unsigned millisecond differences to survive millis() wrap.
void render(uint16_t* pixels, const Game& game, const Screen& screen, uint32_t now);
