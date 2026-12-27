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

Game game{};
Screen ui;
Preferences prefs;
bool saving = false;
bool dirty = true;
uint32_t pausedAt, lastDraw;

void toggleAudio() {
    if (!ui.audio) return;
    ui.muted = !ui.muted;
    Sound::mute(ui.muted);
    if (saving) prefs.putBool("muted",ui.muted);
    Sound::play(Fx::Tap);
}

void start(unsigned level, uint32_t now) {
    sr_start(&game,level,esp_random());
    ui.page = Page::Play;
    ui.level = game.level;
    ui.selected = -1;
    ui.phaseStart = ui.lastInput = now;
    Sound::play(Fx::Mix);
}

void advance(uint32_t now) {
    const Phase before = game.phase;
    sr_step(&game);
    ui.phaseStart = now;
    dirty = true;
    switch (game.phase) {
        case Phase::Ready:
            ui.lastInput = now;
            if (before!=Phase::Reject) Sound::play(Fx::Drop);
            break;
        case Phase::Reject:
            Sound::play(Fx::Reject);
            break;
        case Phase::Clear:
            Sound::play(game.special ? Fx::Special : Fx::Pop,game.chain);
            break;
        case Phase::Mix:
            Sound::play(Fx::Mix);
            break;
        case Phase::Won:
        case Phase::Lost:
            ui.page = Page::Result;
            Sound::play(game.phase==Phase::Won ? Fx::Win : Fx::Lose);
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

void menu(int x, int y, uint32_t now) {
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
    Sound::play(Fx::Tap);
}

int cell(int x, int y) {
    if (unsigned(x-10)>=288 || unsigned(y-10)>=252) return -1;
    return (x-10)/36 + 8*((y-10)/36);
}

// Latch the origin until release so that taps and swipes can coexist.
// Ignore contacts that began while the board was resolving a move.
void input(bool down, int x, int y, uint32_t now) {
    static bool held = false;
    static int origin = -1, previous, x0, y0;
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
        Sound::play(Fx::Swap);
    } else {
        ui.selected=!swipe && previous==origin ? -1 : origin;
        Sound::play(Fx::Tap);
    }
    ui.lastInput=now;
    origin=-1;
    dirty=true;
}
}  // namespace

void begin() {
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

void tick() {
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
}  // namespace App
