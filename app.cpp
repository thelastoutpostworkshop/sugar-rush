#include "app.h"
#include "board.h"
#include "screen.h"
#include "sound.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_random.h>

namespace App {
namespace {
using Sound::Fx;

// Each session owns both its board and its in-progress touch gesture.
// Only the live session is connected to sound and persistent settings.
struct Session {
    Game game{};
    Screen ui;
    bool saving = false, dirty = true;
    uint32_t pausedAt = 0, lastDraw = 0;
    bool held = false;
    int origin = -1, previous = -1, x0 = 0, y0 = 0;

    void cue(Fx effect, int strength = 1);
    void toggleAudio();
    void start(unsigned level, uint32_t now);
    void advance(uint32_t now);
    void menu(int x, int y, uint32_t now);
    void input(bool down, int x, int y, uint32_t now);
    void begin();
    void tick();
};
Session live;
Preferences prefs;

void Session::cue(Fx effect, int strength) {
    if (this == &live) Sound::play(effect,strength);
}

void Session::toggleAudio() {
    if (!ui.audio) return;
    ui.muted = !ui.muted;
    if (this == &live) Sound::mute(ui.muted);
    if (saving) prefs.putBool("muted",ui.muted);
    cue(Fx::Tap);
}

void Session::start(unsigned level, uint32_t now) {
    sr_start(&game,level,this == &live ? esp_random() : 0x12345678u);
    ui.page = Page::Play;
    ui.level = game.level;
    ui.selected = -1;
    ui.phaseStart = ui.lastInput = now;
    cue(Fx::Mix);
}

void Session::advance(uint32_t now) {
    const Phase before = game.phase;
    sr_step(&game);
    ui.phaseStart = now;
    dirty = true;
    switch (game.phase) {
        case Phase::Ready:
            ui.lastInput = now;
            if (before!=Phase::Reject) cue(Fx::Drop);
            break;
        case Phase::Reject:
            cue(Fx::Reject);
            break;
        case Phase::Clear: {
            // The assembly engine already resolved the wave. Select its sound.
            static constexpr Fx effects[] = {
                Fx::Pop, Fx::Beam, Fx::Beam, Fx::Nova, Fx::Fin, Fx::Prism, Fx::Forge
            };
            static constexpr uint8_t pairs[] = {11,13,14,15,33,34,35,44,45,55};
            if (game.combo) {
                for (unsigned i=0; i<sizeof pairs; ++i)
                    if (game.combo==pairs[i]) cue(Fx::Combo,i+1);
            } else {
                cue(effects[game.special],game.chain);
            }
            break;
        }
        case Phase::Mix:
            cue(Fx::Mix);
            break;
        case Phase::Won:
        case Phase::Lost:
            ui.page = Page::Result;
            cue(game.phase==Phase::Won ? Fx::Win : Fx::Lose);
            if (game.score>ui.best) {
                ui.best = game.score;
                if (saving) prefs.putUInt("best",ui.best);
            }
            if (game.phase==Phase::Won && game.level==ui.unlocked && ui.unlocked<Levels) {
                ++ui.unlocked;
                if (saving) prefs.putUInt("unlocked",ui.unlocked);
            }
            break;
        default: break;
    }
}

bool hit(int x, int y, int cx, int cy, int w) {
    return abs(x-cx)<=w/2 && abs(y-cy)<=24;
}

void Session::menu(int x, int y, uint32_t now) {
    switch (ui.page) {
        case Page::Title:
            if (hit(x,y,240,196,182)) return start(ui.level,now);
            if (hit(x,y,450,30,52)) return toggleAudio();
            if (hit(x,y,30,30,52)) ui.page=Page::Guide;
            else if (ui.level>1 && hit(x,y,117,196,52)) --ui.level;
            else if (ui.level<ui.unlocked && hit(x,y,363,196,52)) ++ui.level;
            else return;
            break;
        case Page::Guide:
            if (!hit(x,y,240,216,182)) return;
            ui.page=Page::Title;
            break;
        case Page::Pause:
            if (hit(x,y,240,177,230)) {
                ui.phaseStart += now-pausedAt;
                ui.page=Page::Play;
            } else if (hit(x,y,161,227,146)) return start(game.level,now);
            else if (hit(x,y,319,227,146)) ui.page=Page::Title;
            else return;
            break;
        case Page::Result:
            if (hit(x,y,240,177,230)) {
                const bool next = game.phase==Phase::Won && game.level<Levels;
                return start(game.level+unsigned(next),now);
            }
            if (!hit(x,y,240,227,160)) return;
            ui.level=ui.unlocked;
            ui.page=Page::Title;
            break;
        case Page::Play:
            if (hit(x,y,339,235,50)) return toggleAudio();
            if (hit(x,y,392,235,50) && game.phase==Phase::Ready) {
                ui.selected=-1;
                ui.lastInput=now-6500;
            } else if (hit(x,y,445,235,50)) {
                pausedAt=now;
                ui.page=Page::Pause;
            } else return;
            break;
    }
    cue(Fx::Tap);
}

int cell(int x, int y) {
    if (unsigned(x-10)>=288 || unsigned(y-10)>=252) return -1;
    return (x-10)/36 + 8*((y-10)/36);
}

// Latch the origin until release so that taps and swipes can coexist.
// Ignore contacts that began while the board was resolving a move.
void Session::input(bool down, int x, int y, uint32_t now) {
    const bool pressed=down && !held;
    held=down;
    if (pressed) {
        ui.lastInput=now;
        dirty=true;
        origin=-1;
        const int index=cell(x,y);
        if (ui.page!=Page::Play || index<0) return menu(x,y,now);
        if (game.phase!=Phase::Ready) return;
        origin=index;
        previous=ui.selected;
        ui.selected=index;
        x0=x;
        y0=y;
    }
    if (origin<0) return;

    const int dx=x-x0, dy=y-y0;
    const bool swipe=abs(dx)>=15 || abs(dy)>=15;
    if (down && !swipe) return;
    int from=previous, to=origin;
    if (swipe) {
        from=origin;
        to=origin+(abs(dx)>abs(dy) ? (dx>0 ? 1 : -1) : (dy>0 ? 8 : -8));
    }
    if (from>=0 && to>=0 && sr_swap(&game,from,to)) {
        ui.selected=-1;
        ui.phaseStart=now;
        cue(Fx::Swap);
    } else {
        ui.selected=!swipe && previous==origin ? -1 : origin;
        cue(Fx::Tap);
    }
    ui.lastInput=now;
    origin=-1;
    dirty=true;
}

void Session::begin() {
    saving=prefs.begin("sugar-rush",false);
    if (saving) {
        ui.unlocked=prefs.getUInt("unlocked",1);
        if (ui.unlocked<1 || ui.unlocked>Levels) ui.unlocked=1;
        ui.level=ui.unlocked;
        ui.best=prefs.getUInt("best",0);
        ui.muted=prefs.getBool("muted",false);
    }
    ui.audio=Sound::begin();
    Sound::mute(ui.muted);
    if (!ui.audio) Serial.println("Audio unavailable");
    if (!saving) Serial.println("Progress will only be kept in RAM");
}

void Session::tick() {
    int x,y;
    bool down=Board::touch(x,y);
    uint32_t now=millis();
    input(down,x,y,now);
    if (ui.page==Page::Play && game.duration && now-ui.phaseStart>=game.duration)
        advance(now);

    // Keep polling the GT911 between frames. A settled board costs no LCD
    // transfers until the next gesture or hint pulse.
    uint32_t interval=0;
    if (ui.page==Page::Play) {
        if (game.duration) interval=20;
        else if (ui.selected<0 && now-ui.lastInput>=6500) interval=45;
    } else if (ui.page==Page::Title) interval=65;
    else if (ui.page==Page::Result && game.phase==Phase::Won) interval=40;

    if (dirty || (interval && now-lastDraw>=interval)) {
        dirty=false;
        lastDraw=now;
        render(Board::pixels(),game,ui,ui.page==Page::Pause ? pausedAt : now);
        Board::present();
    }
    delay(1);
}
}  // namespace

void begin() { live.begin(); }
void tick() { live.tick(); }

#if SUGAR_RUSH_TESTS
bool storageReady() { return live.saving; }

const char* checkControls(unsigned& gestures) {
    Session sim;
    sim.ui.audio = true;
    auto& g = sim.game;
    auto& ui = sim.ui;
    // Exercise the pause clock across the millis() wrap.
    uint32_t now = UINT32_MAX-500;
    gestures = 0;
    auto tap = [&](int x, int y) {
        sim.input(true,x,y,now);
        sim.input(false,x,y,now+=32);
        ++gestures;
    };
    auto tapCell = [&](int i) { tap(28+36*(i%8),28+36*(i/8)); };

    tap(30,30);
    if (ui.page!=Page::Guide) return "guide did not open";
    tap(240,216);
    if (ui.page!=Page::Title) return "guide did not close";
    tap(450,30);
    if (!ui.muted) return "mute toggle";
    tap(240,196);
    if (ui.page!=Page::Play || g.phase!=Phase::Mix) return "play button";
    tap(445,235);
    if (ui.page!=Page::Pause) return "pause button";
    now+=1100;
    tap(240,177);
    if (ui.page!=Page::Play || now-ui.phaseStart!=64) return "pause clock";
    sim.advance(now+=g.duration);
    if (g.phase!=Phase::Ready) return "opening deal";
    tapCell(0);
    if (ui.selected!=0) return "first tile";
    tapCell(0);
    if (ui.selected!=-1) return "deselect";
    tap(392,235);
    if (now-ui.lastInput<6500) return "manual hint";

    tapCell(g.hintA);
    tapCell(g.hintB);
    if (g.phase!=Phase::Swap || g.from!=g.hintA || g.to!=g.hintB)
        return "two tap swap";
    tapCell(7);
    if (ui.selected!=-1) return "touch during swap";
    sim.advance(now+=g.duration);
    if (g.phase!=Phase::Clear || g.moves!=17) return "swap did not clear";

    tap(445,235);
    tap(161,227);
    if (ui.page!=Page::Play || g.moves!=18 || g.score) return "retry";
    sim.advance(now+=g.duration);
    const int a = g.hintA, b = g.hintB;
    int x = 28+36*(a%8), y = 28+36*(a/8);
    sim.input(true,x,y,now);
    sim.input(true,x+4,y-3,now+=16);
    if (g.phase!=Phase::Ready || ui.selected!=a) return "swipe threshold";
    x = 28+36*(b%8);
    y = 28+36*(b/8);
    sim.input(true,x,y,now+=16);
    sim.input(false,x,y,now+=32);
    ++gestures;
    if (g.phase!=Phase::Swap || g.from!=unsigned(a) || g.to!=unsigned(b))
        return "swipe direction";

    // Force a short isolated round and exercise the real results menu.
    g.goal = 30;
    for (unsigned i=0; i<128 && g.duration; ++i) sim.advance(now+=g.duration);
    if (ui.page!=Page::Result || g.phase!=Phase::Won || ui.best!=g.score ||
        ui.unlocked!=2) return "result or unlock";
    tap(240,177);
    if (ui.page!=Page::Play || g.level!=2) return "next level";
    tap(445,235);
    tap(319,227);
    if (ui.page!=Page::Title) return "home";
    tap(117,196);
    if (ui.level!=1) return "previous level";
    tap(363,196);
    if (ui.level!=2) return "unlocked level";
    return nullptr;
}
#endif
}  // namespace App
