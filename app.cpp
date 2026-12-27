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

// Each medal takes two bits. Older saves recorded only the highest level
// unlocked, so a level known to have been beaten starts with one star.
static_assert(Levels <= 32);
uint64_t medals(const Screen& ui) {
    uint64_t packed = 0;
    for (unsigned i=0; i<Levels; ++i) packed |= uint64_t(ui.stars[i]) << (2*i);
    return packed;
}

void restore(Screen& ui, unsigned unlocked, uint64_t packed) {
    ui.unlocked = unlocked >= 1 && unlocked <= Levels ? unlocked : 1;
    for (unsigned i=0; i<Levels; ++i) {
        ui.stars[i] = (packed >> (2*i)) & 3;
        if (ui.stars[i] && i+1 >= ui.unlocked) ui.unlocked = i+1 < Levels ? i+2 : Levels;
    }
    for (unsigned i=0; i+1<ui.unlocked; ++i)
        if (!ui.stars[i]) ui.stars[i] = 1;
    ui.level = ui.unlocked;
}

// Each session owns both its board and its in-progress touch gesture.
// Only the live session is connected to sound and persistent settings.
struct Session {
    Game game{};
    Screen ui;
    bool saving = false, dirty = true;
    uint32_t pausedAt = 0, lastDraw = 0;
    bool held = false;
    int origin = -1, previous = -1, x0 = 0, y0 = 0;

    void cue(Fx effect, int strength = 1, unsigned hit = 0);
    void toggleAudio();
    void open(unsigned level, uint32_t now, bool preview = true);
    void play(uint32_t now);
    void beginAction(unsigned id, uint32_t now);
    unsigned impact() const;
    void advance(uint32_t now);
    void menu(int x, int y, uint32_t now);
    void input(bool down, int x, int y, uint32_t now);
    void begin();
    void tick();
};
Session live;
Preferences prefs;

void Session::cue(Fx effect, int strength, unsigned hit) {
    if (this == &live) Sound::play(effect,strength,hit);
}

void Session::toggleAudio() {
    if (!ui.audio) return;
    ui.muted = !ui.muted;
    if (this == &live) Sound::mute(ui.muted);
    if (saving) prefs.putBool("muted",ui.muted);
    cue(Fx::Tap);
}

void Session::open(unsigned level, uint32_t now, bool preview) {
    // The intro and the deal share a single initialized board.
    sr_start(&game,level,this == &live ? esp_random() : 0x12345678u);
    ui.page = Page::Intro;
    ui.level = game.level;
    ui.selected = -1;
    ui.booster = 0;
    ui.phaseStart = ui.lastInput = now;
    if (preview) cue(Fx::Tap);
    else play(now);
}

void Session::play(uint32_t now) {
    ui.page = Page::Play;
    ui.phaseStart = ui.lastInput = now;
    cue(Fx::Mix);
}

// Several materials can break on the same wave. Give the rarer event
// priority, with a fruit reaching the exit taking precedence over any hit.
unsigned Session::impact() const {
    unsigned kind = 0;
    for (uint8_t h : game.hit) if (h > kind) kind = h;
    return kind;
}

void Session::beginAction(unsigned id, uint32_t now) {
    ui.selected = -1;
    ui.booster = 0;
    ui.phaseStart = now;
    if (id == Hammer) cue(Fx::Hammer,1,impact());
    else if (id == Switch) cue(Fx::Switch);
    else if (id == Shuffle) cue(Fx::Shuffle);
    else cue(Fx::Swap);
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
            const unsigned material = impact();
            if (game.combo) {
                for (unsigned i=0; i<sizeof pairs; ++i)
                    if (game.combo==pairs[i]) cue(Fx::Combo,i+1,material);
            } else {
                cue(effects[game.special],game.chain,material);
            }
            break;
        }
        case Phase::Bonus:
            cue(Fx::Bonus);
            break;
        case Phase::Grow:
            cue(Fx::Grow);
            break;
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
            if (game.phase==Phase::Won) {
                uint8_t& best = ui.stars[game.level-1];
                if (game.stars>best) {
                    best = game.stars;
                    if (saving) prefs.putULong64("stars",medals(ui));
                }
                if (game.level==ui.unlocked && ui.unlocked<Levels) {
                    ++ui.unlocked;
                    if (saving) prefs.putUInt("unlocked",ui.unlocked);
                }
            }
            break;
        default: break;
    }
}

bool hit(int x, int y, int cx, int cy, int w, int h=48) {
    return abs(x-cx)<=w/2 && abs(y-cy)<=h/2;
}

void Session::menu(int x, int y, uint32_t now) {
    switch (ui.page) {
        case Page::Title:
            if (hit(x,y,240,196,182)) return open(ui.level,now);
            if (hit(x,y,450,30,52)) return toggleAudio();
            if (hit(x,y,30,30,52)) {
                ui.guideTools=false;
                ui.page=Page::Guide;
            } else if (hit(x,y,240,246,146,40)) {
                ui.mapPage=(ui.level-1)/10;
                ui.page=Page::Map;
            } else if (ui.level>1 && hit(x,y,117,196,52)) --ui.level;
            else if (ui.level<ui.unlocked && hit(x,y,363,196,52)) ++ui.level;
            else return;
            break;
        case Page::Guide:
            if (hit(x,y,84,216,112)) ui.guideTools=!ui.guideTools;
            else if (hit(x,y,240,216,182)) ui.page=Page::Title;
            else return;
            break;
        case Page::Map:
            if (hit(x,y,52,29,84)) ui.page=Page::Title;
            else if (ui.mapPage && hit(x,y,28,144,46)) --ui.mapPage;
            else if ((ui.mapPage+1)*10<Levels && hit(x,y,452,144,46)) ++ui.mapPage;
            else {
                for (int i=0; i<10; ++i) if (hit(x,y,mapX(i),mapY(i),52,52)) {
                    const unsigned level = ui.mapPage*10+i+1;
                    if (level>ui.unlocked) return cue(Fx::Reject);
                    return open(level,now);
                }
                return;
            }
            break;
        case Page::Intro:
            if (hit(x,y,240,216,178)) return play(now);
            if (!hit(x,y,84,216,112)) return;
            ui.mapPage=(ui.level-1)/10;
            ui.page=Page::Map;
            break;
        case Page::Pause:
            if (hit(x,y,240,177,230)) {
                ui.phaseStart += now-pausedAt;
                ui.page=Page::Play;
            } else if (hit(x,y,161,227,146)) return open(game.level,now,false);
            else if (hit(x,y,319,227,146)) ui.page=Page::Title;
            else return;
            break;
        case Page::Result:
            if (hit(x,y,240,177,230)) {
                const bool next = game.phase==Phase::Won && game.level<Levels;
                return open(game.level+unsigned(next),now,next);
            }
            if (!hit(x,y,240,227,160)) return;
            ui.level=ui.unlocked;
            ui.page=Page::Title;
            break;
        case Page::Play:
            if (hit(x,y,339,235,50)) return toggleAudio();
            if (game.phase==Phase::Ready) {
                for (unsigned id=Hammer; id<=Shuffle; ++id) {
                    if (!hit(x,y,339+53*(id-1),184,46,44)) continue;
                    if (!(game.boosters & (1u<<(id-1)))) return cue(Fx::Reject);
                    if (id==Shuffle) {
                        if (sr_boost(&game,id,0,0)) return beginAction(id,now);
                        return cue(Fx::Reject);
                    }
                    ui.selected=-1;
                    ui.booster=ui.booster==id ? 0 : id;
                    return cue(Fx::Tap);
                }
            }
            if (hit(x,y,392,235,50) && game.phase==Phase::Ready) {
                ui.selected=-1;
                ui.booster=0;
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
    if (down && (!swipe || ui.booster==Hammer)) return;
    int from=previous, to=origin;
    if (swipe) {
        from=origin;
        to=origin+(abs(dx)>abs(dy) ? (dx>0 ? 1 : -1) : (dy>0 ? 8 : -8));
    }
    if (ui.booster==Hammer) {
        // Only strike a tile if the finger releases on the original target.
        if (cell(x,y)==origin && sr_boost(&game,Hammer,origin,origin)) beginAction(Hammer,now);
        else cue(Fx::Reject);
        ui.selected=-1;
    } else if (from>=0 && to>=0 && to<56 &&
               (ui.booster==Switch ? sr_boost(&game,Switch,from,to) : sr_swap(&game,from,to))) {
        beginAction(ui.booster,now);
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
        restore(ui,prefs.getUInt("unlocked",1),prefs.getULong64("stars",0));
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

    // Poll between frames. Only the low-move alert and hints animate at rest.
    uint32_t interval=0;
    if (ui.page==Page::Play) {
        if (game.duration) interval=20;
        else if (ui.selected<0 && !ui.booster && now-ui.lastInput>=6500) interval=45;
        else if (game.moves<5) interval=60;
    } else if (ui.page==Page::Title) interval=65;
    else if (ui.page==Page::Map || ui.page==Page::Intro) interval=60;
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
    uint32_t now = 0;
    gestures = 0;
    auto tap = [&](int x, int y) {
        sim.input(true,x,y,now);
        sim.input(false,x,y,now+=32);
        ++gestures;
    };
    auto tapCell = [&](int i) { tap(28+36*(i%8),28+36*(i/8)); };
    auto settle = [&]() {
        for (unsigned i=0; i<256 && g.duration; ++i) sim.advance(now+=g.duration);
        return !g.duration;
    };

    // Exercise migration and the highest packed bits without opening preferences.
    Screen saved;
    restore(saved,12,0);
    if (saved.level!=12 || saved.stars[0]!=1 || saved.stars[10]!=1 || saved.stars[11])
        return "legacy unlock";
    saved.stars[0]=2;
    saved.stars[Levels-1]=3;
    restore(saved,1,medals(saved));
    if (saved.level!=Levels || saved.stars[0]!=2 || saved.stars[Levels-1]!=3)
        return "star storage";

    tap(30,30);
    if (ui.page!=Page::Guide) return "guide did not open";
    tap(84,216);
    if (!ui.guideTools) return "tools guide";
    tap(240,216);
    if (ui.page!=Page::Title) return "guide did not close";
    tap(450,30);
    if (!ui.muted) return "mute toggle";
    tap(240,246);
    if (ui.page!=Page::Map || ui.mapPage) return "map did not open";
    tap(mapX(1),mapY(1));
    if (ui.page!=Page::Map || ui.level!=1) return "locked map node";
    tap(452,144);
    tap(452,144);
    tap(452,144);
    if (ui.mapPage!=2) return "last map page";
    tap(28,144);
    if (ui.mapPage!=1) return "middle map page";
    tap(28,144);
    tap(mapX(0),mapY(0));
    if (ui.page!=Page::Intro || g.level!=1 || !g.goal) return "map level preview";
    tap(84,216);
    if (ui.page!=Page::Map || ui.mapPage) return "preview back to map";
    tap(52,29);
    if (ui.page!=Page::Title) return "map back home";
    tap(240,196);
    if (ui.page!=Page::Intro || g.phase!=Phase::Mix) return "play button";
    // Exercise the pause clock across the millis() wrap.
    now = UINT32_MAX-100;
    tap(240,216);
    if (ui.page!=Page::Play || g.phase!=Phase::Mix) return "start button";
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
    tap(445,184);
    if (g.boosters!=7 || g.phase!=Phase::Swap) return "booster during swap";
    sim.advance(now+=g.duration);
    if (g.phase!=Phase::Clear || g.moves!=17) return "swap did not clear";

    tap(445,235);
    tap(161,227);
    if (ui.page!=Page::Play || g.moves!=18 || g.score) return "retry";
    sim.advance(now+=g.duration);
    tap(339,184);
    if (ui.booster!=Hammer) return "hammer select";
    tap(339,184);
    if (ui.booster || g.boosters!=7) return "hammer cancel";
    tap(339,184);
    tapCell(0);
    if (ui.booster || ui.selected!=-1 || g.phase!=Phase::Clear || g.boosters!=6 ||
        !settle() || g.phase!=Phase::Ready || g.moves!=18) return "hammer use";
    tap(339,184);
    if (ui.booster) return "spent hammer";
    tap(392,184);
    tapCell(0);
    tapCell(55);
    if (ui.booster!=Switch || g.boosters!=6 || g.phase!=Phase::Ready)
        return "invalid switch";
    tapCell(55);
    tapCell(g.hintA);
    tapCell(g.hintB);
    if (g.phase!=Phase::Swap || g.boosters!=4 || ui.booster ||
        !settle() || g.phase!=Phase::Ready || g.moves!=18) return "free switch";
    tap(445,184);
    if (g.phase!=Phase::Mix || g.boosters || !settle() ||
        g.phase!=Phase::Ready || g.moves!=18) return "shuffle";
    tap(445,184);
    if (g.phase!=Phase::Ready) return "spent shuffle";
    tap(445,235);
    tap(161,227);
    if (g.boosters!=7 || !settle() || g.phase!=Phase::Ready) return "booster reset";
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
    g.star2 = 30;
    g.star3 = 31;
    if (!settle() || ui.page!=Page::Result || g.phase!=Phase::Won || ui.best!=g.score ||
        ui.unlocked!=2 || g.stars!=3 || ui.stars[0]!=3) return "result or unlock";
    tap(240,177);
    if (ui.page!=Page::Intro || g.level!=2 || !g.goal) return "next level";
    tap(240,216);
    if (ui.page!=Page::Play) return "next start";
    tap(445,235);
    tap(319,227);
    if (ui.page!=Page::Title) return "home";
    tap(117,196);
    if (ui.level!=1) return "previous level";
    tap(363,196);
    if (ui.level!=2) return "unlocked level";

    // Replay with a low star rating. The higher mark must survive.
    tap(240,246);
    tap(mapX(0),mapY(0));
    tap(240,216);
    if (!settle() || g.level!=1 || g.phase!=Phase::Ready) return "map replay";
    g.moves=1;
    g.goal=30;
    g.star2=99998;
    g.star3=99999;
    tapCell(g.hintA);
    tapCell(g.hintB);
    if (!settle() || g.phase!=Phase::Won || g.stars!=1 ||
        ui.stars[0]!=3 || ui.unlocked!=2) return "best stars lost";
    tap(240,227);
    if (ui.page!=Page::Title || ui.level!=2) return "result home";
    ui.unlocked=Levels;
    tap(240,246);
    tap(452,144);
    tap(452,144);
    tap(mapX(9),mapY(9));
    if (ui.page!=Page::Intro || g.level!=Levels || g.goal) return "final level preview";
    tap(84,216);
    if (ui.page!=Page::Map || ui.mapPage!=2) return "map page lost";
    return nullptr;
}
#endif
}  // namespace App
