#pragma once
#include "engine.h"

enum class Page { Title, Guide, Play, Pause, Result, Map, Intro,
                  Rewards, Shop, Wheel, Stats, Chests, Calendar, World, Tutorial };

// Node centers for the ten stops on each illustrated map. The touch handler
// uses these exact same coordinates. Stops 5..9 run from right to left.
constexpr int mapX(int i) { return 80+80*(i<5 ? i : 9-i); }
constexpr int mapY(int i) { return i<5 ? (i%2 ? 78 : 108) : (i%2 ? 188 : 218); }

// Shared touch targets and track endpoints for the speaker panel.
namespace VolumePanel {
constexpr int left=130, right=350, trackY=127, minusX=73, plusX=407;
constexpr int buttonsY=199, muteX=108, musicX=240, doneX=372;
constexpr int step=5;
}

struct Screen : Progress {
    Page page = Page::Title;
    unsigned level = 1, loadout = 0, outfit = 0;
    unsigned mixLevels[3] = {100,100,100};
    bool mixOpen = false;
    int selected = -1;
    bool muted = false, audio = false, volumeOpen = false;
    unsigned volume = 100;  // last audible setting, restored on unmute
    unsigned volumePercent() const { return muted ? 0 : volume; }
    uint32_t phaseStart = 0, lastInput = 0;
    unsigned mapPage = 0, booster = 0;
    bool guideTools = false;
    int dragX = 0, dragY = 0;
    unsigned difficulty = 0;
    bool daily = false, achievePage = false, music = true;
    char date[12]{};
    uint32_t spinStart = 0;
    bool spinning = false;
    uint32_t notice = 0, noticeStart = 0;
};

// All timing uses unsigned millisecond differences to survive millis() wrap.
void render(uint16_t* pixels, const Game& game, const Screen& screen, uint32_t now);
