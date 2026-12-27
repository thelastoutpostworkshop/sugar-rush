#pragma once
#include "engine.h"

enum class Page { Title, Guide, Play, Pause, Result, Map, Intro };

// Node centers for the ten stops on each illustrated map. The touch handler
// uses these exact same coordinates. Stops 5..9 run from right to left.
constexpr int mapX(int i) { return 80+80*(i<5 ? i : 9-i); }
constexpr int mapY(int i) { return i<5 ? (i%2 ? 78 : 108) : (i%2 ? 188 : 218); }

struct Screen {
    Page page = Page::Title;
    unsigned level = 1, unlocked = 1, best = 0;
    int selected = -1;
    bool muted = false, audio = false;
    uint32_t phaseStart = 0, lastInput = 0;
    uint8_t stars[Levels]{};
    unsigned mapPage = 0, booster = 0;
    bool guideTools = false;
};

// All timing uses unsigned millisecond differences to survive millis() wrap.
void render(uint16_t* pixels, const Game& game, const Screen& screen, uint32_t now);
