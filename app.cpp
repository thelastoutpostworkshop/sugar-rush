#include "app.h"
#include "board.h"
#include "screen.h"
#include "sound.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_random.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace App {
namespace {
using Sound::Fx;

// Read the 30-level release's packed ratings once, then use a dedicated
// NVS key for the complete v4 progress snapshot. Keep the old key intact.
void restore(Screen& ui, unsigned unlocked, uint64_t packed) {
    ui.unlocked = unlocked >= 1 && unlocked <= 30 ? unlocked : 1;
    for (unsigned i=0; i<30; ++i) {
        ui.stars[i] = (packed >> (2*i)) & 3;
        if (ui.stars[i] && i+1 >= ui.unlocked) ui.unlocked = i+2;
    }
    for (unsigned i=0; i+1<ui.unlocked; ++i)
        if (!ui.stars[i]) ui.stars[i] = 1;
    ui.level = ui.unlocked;
}

// Previous 100-level saves had a 100-byte star array followed by the
// same 22 words of progress. Never write through the old preferences key.
bool migrate(const uint8_t (&old)[188], Progress& state) {
    static_assert(sizeof(Progress)-offsetof(Progress,unlocked)==88);
    Progress candidate{};
    memcpy(candidate.stars,old,100);
    memcpy(&candidate.unlocked,old+100,88);
    if (!candidate.unlocked || candidate.unlocked>100) return false;
    for (unsigned i=0; i<100; ++i) if (candidate.stars[i]>3) return false;
    if (candidate.stars[99]) candidate.unlocked=101;
    state=candidate;
    return true;
}

constexpr const char* mixKey[]={"volMusic","volFx","volVoice"};

unsigned tutorialBit(unsigned level) {
    // One first visit per region plus the early mechanics within a world.
    if (level%10==1) return 1u<<((level-1)/10);
    constexpr unsigned lessons[]={4,7,10,13,16,19,22,34,103,116,145,175};
    for (unsigned i=0; i<sizeof(lessons)/sizeof(lessons[0]); ++i)
        if (level==lessons[i]) return 1u<<(20+i);
    return 0;
}

// Offline calendar. The first day of 2000 is 1. Start at the build date
// on a new device. A powered-off board has no reliable wall clock.
unsigned monthDays(unsigned y, unsigned m) {
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return days[m-1]+unsigned(m==2 && y%4==0);
}
unsigned buildDay() {
    const char* date=__DATE__;
    const char* months="JanFebMarAprMayJunJulAugSepOctNovDec";
    unsigned day=atoi(date+4), year=atoi(date+7);
    for (unsigned y=2000; y<year; ++y) day+=365+(y%4==0);
    for (unsigned m=1; m<12 && strncmp(date,months+3*(m-1),3); ++m)
        day+=monthDays(year,m);
    return day;
}
constexpr unsigned LastDay=36525; // 2099-12-31
void formatDay(Screen& ui) {
    if (!ui.day || ui.day>LastDay) ui.day=buildDay();
    unsigned d=ui.day,y=2000,m=1;
    while (d>365+(y%4==0u ? 1u : 0u)) { d-=365+(y%4==0); ++y; }
    while (d>monthDays(y,m)) { d-=monthDays(y,m); ++m; }
    snprintf(ui.date,sizeof ui.date,"%04u-%02u-%02u",y,m,d);
}

// Each session owns both its board and its in-progress touch gesture.
// Only the live session is connected to sound and persistent settings.
struct Session {
    Game game{};
    Screen ui;
    bool saving = false, dirty = true;
    uint32_t pausedAt = 0, lastDraw = 0, dayStart = 0;
    unsigned region = 0, lastStock = 0;
    uint32_t worlds = 0, tutorials = 0;
    int mixDrag = -1;
    void persist();
    void updateTimers(uint32_t now);
    bool held = false;
    int origin = -1, previous = -1, x0 = 0, y0 = 0;

    void cue(Fx effect, int strength = 1, unsigned hit = 0);
    bool draggingVolume = false;
    unsigned volumeBeforeDrag = 100;
    void openVolume(uint32_t now);
    void adjustVolume(bool pressed, bool down, int x, int y, uint32_t now);
    void setVolume(int percent, bool commit);
    void toggleMusic();
    void open(unsigned level, uint32_t now, bool preview = true, bool daily = false);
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

void Session::openVolume(uint32_t now) {
    if (!ui.audio) return;
    pausedAt=now;
    ui.volumeOpen=true;
    ui.mixOpen=false;
}

void Session::toggleMusic() {
    ui.music=!ui.music;
    if (saving) prefs.putBool("music",ui.music);
}

void Session::setVolume(int percent, bool commit) {
    // At zero keep the last audible setting for Unmute, even when a
    // continuous drag passed through several intermediate values.
    ui.muted=percent<=0;
    if (!ui.muted) ui.volume=percent>100 ? 100 : unsigned(percent);
    else if (draggingVolume) ui.volume=volumeBeforeDrag;
    if (this==&live) {
        if (!ui.muted) Sound::volume(ui.volume);
        Sound::mute(ui.muted);
    }
    if (commit) {
        if (saving) {
            prefs.putUInt("volume",ui.volume);
            prefs.putBool("muted",ui.muted);
        }
        cue(Fx::Tap);
    }
    dirty=true;
}

void Session::persist() {
    if (saving) {
        const Progress& state=ui;
        if (prefs.putBytes("campaign4",&state,sizeof state)!=sizeof state)
            Serial.println("Could not save Sugar Rush progress");
    }
}

void Session::open(unsigned level, uint32_t now, bool preview, bool daily) {
    // The intro and the deal share a single initialized board.
    ui.daily=daily;
    sr_open(&game,&ui,level,this == &live ? esp_random() : 0x12345678u,ui.difficulty,daily);
    ui.dragX=ui.dragY=0;
    ui.page = Page::Intro;
    ui.notice=ui.loadout=0;
    const uint32_t world=1u<<((game.level-1)/10);
    if (preview && !daily && !(worlds&world)) {
        ui.page=Page::World;
        worlds|=world;
        if (saving) prefs.putUInt("worlds",worlds);
    }
    if (!daily) ui.level = game.level;
    ui.selected = -1;
    ui.booster = 0;
    ui.phaseStart = ui.lastInput = now;
    if (preview) cue(Fx::Tap);
    else play(now);
}

void Session::play(uint32_t now) {
    ui.page = Page::Play;
    ui.phaseStart = ui.lastInput = now;
    cue(ui.loadout ? Fx::Powerup : Fx::Mix);
}

// Several materials can break on the same wave. Give the rarer event
// priority, with a fruit reaching the exit taking precedence over any hit.
unsigned Session::impact() const {
    unsigned kind = 0;
    for (uint8_t h : game.hit) if (h <= Fruit && h > kind) kind = h;
    return kind;
}

void Session::beginAction(unsigned id, uint32_t now) {
    ui.selected = -1;
    ui.booster = 0;
    ui.phaseStart = now;
    if (id && ui.inventory[id-1]<lastStock) persist();
    if (id == Hammer) cue(Fx::Hammer,1,impact());
    else if (id == Switch) cue(Fx::Switch);
    else if (id == Shuffle) cue(Fx::Shuffle);
    else cue(Fx::Swap);
}

void Session::advance(uint32_t now) {
    const Phase before = game.phase;
    const unsigned oldTurn=game.turns;
    sr_step(&game);
    ui.phaseStart = now;
    dirty = true;
    switch (game.phase) {
        case Phase::Ready:
            ui.lastInput = now;
            if (before==Phase::Mix && !ui.daily && !game.turns) {
                const unsigned bit=tutorialBit(game.level);
                if (bit && !(tutorials&bit)) {
                    tutorials|=bit;
                    if (saving) prefs.putUInt("lessons",tutorials);
                    ui.page=Page::Tutorial;
                }
            }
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
            if (this==&live) {
                if (game.cleared>=30 || game.chain==5) Sound::announce(Sound::Voice::SugarStorm);
                else if (game.combo || game.chain==4) Sound::announce(Sound::Voice::Amazing);
                else if (game.chain==3) Sound::announce(Sound::Voice::Sweet);
            }
            if (game.freed) cue(Fx::Rescue);
            else if (game.revealed) cue(Fx::Mystery);
            else if (game.combo) {
                for (unsigned i=0; i<sizeof pairs; ++i)
                    if (game.combo==pairs[i]) cue(Fx::Combo,i+1,material);
            } else {
                cue(effects[game.special],game.chain,material);
            }
            break;
        }
        case Phase::Stage:
            cue(Fx::Stage);
            break;
        case Phase::Belt:
            cue(Fx::Belt);
            break;
        case Phase::Fall:
            if (game.attack && game.turns!=oldTurn) cue(game.bossHP ? Fx::Boss : Fx::Shield);
            else if ((game.portalIn && game.portalOut && game.source[game.portalOut-1]==game.portalIn) ||
                     (game.reserve && game.flags && game.source[game.flags-1]==game.reserve))
                cue(Fx::Portal);
            break;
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
            cue(game.expired ? Fx::Bomb : game.phase==Phase::Won ? Fx::Win : Fx::Lose);
            if (this==&live) Sound::announce(game.phase==Phase::Won ? Sound::Voice::Victory : Sound::Voice::Encourage);
            // A recoverable loss is settled only after declining extra moves.
            if ((game.phase==Phase::Won || game.expired || game.continued) &&
                sr_record(&game,&ui,ui.daily)) persist();
            break;
        default: break;
    }
}

bool hit(int x, int y, int cx, int cy, int w, int h=48) {
    return abs(x-cx)<=w/2 && abs(y-cy)<=h/2;
}

void Session::adjustVolume(bool pressed, bool down, int x, int y, uint32_t now) {
    using namespace VolumePanel;
    if (ui.mixOpen) {
        if (pressed) {
            if (hit(x,y,240,238,154,44)) {
                ui.mixOpen=false;
                dirty=true;
                return cue(Fx::Tap);
            }
            for (int i=0; i<3; ++i)
                if (hit(x,y,290,86+52*i,282,50)) mixDrag=i;
        }
        if (mixDrag<0) return;
        if (!down) {
            if (saving) prefs.putUInt(mixKey[mixDrag],ui.mixLevels[mixDrag]);
            if (mixDrag==2 && this==&live) Sound::announce(Sound::Voice::Sweet);
            else cue(Fx::Tap);
            mixDrag=-1;
            return;
        }
        const unsigned v=x<=170 ? 0 : x>=410 ? 100 : ((x-170+6)/12)*5;
        if (v!=ui.mixLevels[mixDrag]) {
            ui.mixLevels[mixDrag]=v;
            if (this==&live) Sound::channels(ui.mixLevels[0],ui.mixLevels[1],ui.mixLevels[2]);
            dirty=true;
        }
        return;
    }
    if (pressed && hit(x,y,119,65,132,48)) {
        ui.mixOpen=true;
        dirty=true;
        return cue(Fx::Tap);
    }
    if (pressed) {
        ui.lastInput=now;
        dirty=true;
        const int level=int(ui.volumePercent());
        if (hit(x,y,minusX,trackY,58,56)) return setVolume(level-step,true);
        if (hit(x,y,plusX,trackY,58,56)) return setVolume(level+step,true);
        if (hit(x,y,muteX,buttonsY,116)) return setVolume(ui.muted ? int(ui.volume) : 0,true);
        if (hit(x,y,musicX,buttonsY,132)) {
            toggleMusic();
            return cue(Fx::Tap);
        }
        if (hit(x,y,doneX,buttonsY,116) || !hit(x,y,240,134,424,222)) {
            ui.volumeOpen=false;
            if (ui.page==Page::Play) ui.phaseStart+=now-pausedAt;
            return cue(Fx::Tap);
        }
        if (hit(x,y,(left+right)/2,trackY,right-left+44,64)) {
            draggingVolume=true;
            volumeBeforeDrag=ui.volume;
        }
    }
    if (!draggingVolume) return;
    if (!down) {
        // A release has no new position. Save the final preview just once.
        setVolume(int(ui.volumePercent()),true);
        draggingVolume=false;
        return;
    }
    constexpr int spacing=(right-left)/(100/step);
    const int percent=x<=left ? 0 : x>=right ? 100 : (x-left+spacing/2)/spacing*step;
    if (percent!=int(ui.volumePercent())) setVolume(percent,false);
}

void Session::menu(int x, int y, uint32_t now) {
    switch (ui.page) {
        case Page::Title:
            if (hit(x,y,240,196,182)) return open(ui.level,now);
            if (hit(x,y,450,30,52)) return openVolume(now);
            if (hit(x,y,30,30,52)) {
                ui.guideTools=false;
                ui.page=Page::Guide;
            } else if (hit(x,y,321,246,164,40)) {
                ui.page=Page::Rewards;
            } else if (hit(x,y,159,246,146,40)) {
                ui.mapPage=(ui.level-1)/10;
                ui.page=Page::Map;
            } else if (ui.level>1 && hit(x,y,117,196,52)) --ui.level;
            else if (ui.level<ui.unlocked && hit(x,y,363,196,52)) ++ui.level;
            else return;
            break;
        case Page::Guide:
            if (hit(x,y,397,216,112)) {
                toggleMusic();
            } else if (hit(x,y,84,216,112)) ui.guideTools=!ui.guideTools;
            else if (hit(x,y,240,216,182)) ui.page=Page::Title;
            else return;
            break;
        case Page::Rewards:
            ui.notice=0;
            if (hit(x,y,62,30,98)) ui.page=Page::Title;
            else if (hit(x,y,418,30,98)) ui.page=Page::Calendar;
            else if (hit(x,y,94,106,140,92)) return open(1,now,true,true);
            else if (hit(x,y,240,106,140,92)) ui.page=Page::Wheel;
            else if (hit(x,y,386,106,140,92)) ui.page=Page::Shop;
            else if (hit(x,y,94,207,140,92)) {
                ui.page=Page::Stats;
                ui.achievePage=false;
            } else if (hit(x,y,240,207,140,92)) {
                ui.difficulty=(ui.difficulty+1)%3;
                if (saving) prefs.putUInt("mode",ui.difficulty);
            } else if (hit(x,y,386,207,140,92)) ui.page=Page::Chests;
            else return;
            break;
        case Page::Calendar:
        case Page::Chests:
        case Page::Stats:
        case Page::Shop:
        case Page::Wheel:
            if (ui.spinning) return;
            if (hit(x,y,62,30,98)) {
                ui.page=Page::Rewards;
                break;
            }
            if (ui.page==Page::Calendar) {
                if (hit(x,y,91,121,60) && ui.day>1) --ui.day;
                else if (hit(x,y,389,121,60) && ui.day<LastDay) ++ui.day;
                else return;
                formatDay(ui);
                dayStart=now;
                persist();
            } else if (ui.page==Page::Stats && hit(x,y,336,223,176)) {
                ui.outfit=sr_outfit(&ui,ui.outfit+1);
                if (saving) prefs.putUInt("outfit",ui.outfit);
            } else if (ui.page==Page::Stats && hit(x,y,146,223,182)) {
                ui.achievePage=!ui.achievePage;
            } else if (ui.page==Page::Shop) {
                for (unsigned id=1; id<=3; ++id) if (hit(x,y,94+146*(id-1),210,134)) {
                    const bool ok=sr_buy(&ui,id);
                    if (ok) persist();
                    ui.notice=ok ? 1 : 2;
                    ui.noticeStart=now;
                    return cue(ok ? Fx::Reward : Fx::Reject);
                }
                return;
            } else if (ui.page==Page::Wheel && hit(x,y,354,182,170)) {
                if (!sr_spin(&ui,this==&live ? esp_random() : 0)) return cue(Fx::Reject);
                ui.spinning=true;
                ui.spinStart=now;
                persist();
                return cue(Fx::Wheel);
            } else if (ui.page==Page::Chests && hit(x,y,240,217,178)) {
                if (!sr_chest(&ui)) return cue(Fx::Reject);
                ui.notice=3;
                ui.noticeStart=now;
                persist();
                return cue(Fx::Reward);
            } else return;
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
        case Page::World:
            ui.page=Page::Intro;
            ui.phaseStart=now;
            break;
        case Page::Tutorial:
            // Tutorial touches are handled before this menu.
            return;
        case Page::Intro:
            if (!ui.daily) for (unsigned i=1; i<=3; ++i) {
                if (!hit(x,y,105+70*i,157,64,44)) continue;
                ui.loadout=ui.loadout==i ? 0 : i;
                ui.notice=0;
                return cue(Fx::Tap);
            }
            if (hit(x,y,240,216,178)) {
                if (ui.loadout) {
                    if (!sr_launch(&game,&ui,ui.loadout)) {
                        ui.notice=2;
                        ui.noticeStart=now;
                        return cue(Fx::Reject);
                    }
                    persist();
                }
                ui.notice=0;
                return play(now);
            }
            if (!hit(x,y,84,216,112)) return;
            if (ui.daily) {
                ui.daily=false;
                ui.page=Page::Rewards;
                break;
            }
            ui.mapPage=(ui.level-1)/10;
            ui.page=Page::Map;
            break;
        case Page::Pause:
            if (hit(x,y,240,177,230)) {
                ui.phaseStart += now-pausedAt;
                ui.page=Page::Play;
            } else if (hit(x,y,161,227,146)) return open(game.level,now,false,ui.daily);
            else if (hit(x,y,319,227,146)) {
                ui.daily=false;
                ui.page=Page::Title;
            }
            else return;
            break;
        case Page::Result:
            if (game.phase==Phase::Lost) {
                if (!game.expired && !game.continued && hit(x,y,240,172,228)) {
                    if (!sr_continue(&game,&ui)) {
                        ui.notice=2;
                        ui.noticeStart=now;
                        return cue(Fx::Reject);
                    }
                    ui.notice=0;
                    persist();
                    ui.page=Page::Play;
                    ui.phaseStart=ui.lastInput=now;
                    return cue(Fx::Revive);
                }
                const bool retry=hit(x,y,161,227,146);
                if (!retry && !hit(x,y,319,227,146)) return;
                if (sr_record(&game,&ui,ui.daily)) persist();
                if (retry) return open(game.level,now,!ui.daily,ui.daily);
            } else {
                if (hit(x,y,240,177,230)) {
                    if (ui.daily) return open(1,now,false,true);
                    const bool next=game.level<Levels;
                    return open(game.level+unsigned(next),now,true);
                }
                if (!hit(x,y,240,227,160)) return;
            }
            ui.level=ui.unlocked;
            ui.daily=false;
            ui.page=Page::Title;
            break;
        case Page::Play:
            if (hit(x,y,339,235,50)) return openVolume(now);
            if (game.phase==Phase::Ready) {
                for (unsigned id=Hammer; id<=Shuffle; ++id) {
                    if (!hit(x,y,339+53*(id-1),184,46,44)) continue;
                    lastStock=ui.inventory[id-1];
                    if (!(game.boosters & (1u<<(id-1))) && !lastStock) return cue(Fx::Reject);
                    if (id==Shuffle) {
                        if (sr_tool(&game,&ui,id,0,0)) return beginAction(id,now);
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
    if (ui.volumeOpen) return adjustVolume(pressed,down,x,y,now);
    if (pressed) {
        ui.lastInput=now;
        dirty=true;
        origin=-1;
        const int index=cell(x,y);
        if (ui.page==Page::Tutorial) {
            ui.page=Page::Play;
            if (index!=int(game.hintA) && index!=int(game.hintB)) return;
        }
        if (ui.page==Page::Play && game.bonus && hit(x,y,154,226,124)) {
            sr_skip(&game);
            advance(now);
            return;
        }
        if (ui.page!=Page::Play || index<0) return menu(x,y,now);
        if (game.phase!=Phase::Ready) return;
        if (ui.booster!=Hammer && game.kind[index]) {
            ui.selected=-1;
            return;
        }
        origin=index;
        previous=ui.selected;
        ui.selected=index;
        x0=x;
        y0=y;
    }
    if (origin<0) return;

    const int dx=x-x0, dy=y-y0;
    // A tile is 36 px. Commit a deliberate swipe before a half-tile,
    // or accept a shorter flick on release. Ignore tiny diagonal jitter.
    const int ax=abs(dx), ay=abs(dy);
    const int travel=ax>ay ? ax : ay;
    const bool swipe=travel>=10 && (abs(ax-ay)>=3 || travel>=18);
    if (down && ui.booster==Hammer) return;
    if (down && (!swipe || travel<15)) {
        const int u=abs(dx)>abs(dy) ? dx : 0, v=u ? 0 : dy;
        if (u!=ui.dragX || v!=ui.dragY) {
            ui.dragX=u;
            ui.dragY=v;
            dirty=true;
        }
        return;
    }
    ui.dragX=ui.dragY=0;
    int from=previous, to=origin;
    if (swipe) {
        from=origin;
        to=origin+(abs(dx)>abs(dy) ? (dx>0 ? 1 : -1) : (dy>0 ? 8 : -8));
    }
    if (ui.booster==Hammer) {
        // Only strike a tile if the finger releases on the original target.
        if (cell(x,y)==origin && sr_tool(&game,&ui,Hammer,origin,origin)) beginAction(Hammer,now);
        else cue(Fx::Reject);
        ui.selected=-1;
    } else if (from>=0 && to>=0 && to<56 &&
               (ui.booster==Switch ? sr_tool(&game,&ui,Switch,from,to) : sr_swap(&game,from,to))) {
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
        Progress state{};
        uint8_t legacy[188];
        if ((prefs.getBytesLength("campaign4")==sizeof state &&
             prefs.getBytes("campaign4",&state,sizeof state)==sizeof state &&
             state.unlocked && state.unlocked<=Levels) ||
            (prefs.getBytesLength("campaign3")==sizeof legacy &&
             prefs.getBytes("campaign3",legacy,sizeof legacy)==sizeof legacy && migrate(legacy,state))) {
            static_cast<Progress&>(ui)=state;
            ui.level=ui.unlocked;
        } else {
            restore(ui,prefs.getUInt("unlocked",1),prefs.getULong64("stars",0));
            ui.best=prefs.getUInt("best",0);
        }
        worlds=prefs.getUInt("worlds",0);
        tutorials=prefs.getUInt("lessons",0);
        ui.outfit=sr_outfit(&ui,prefs.getUInt("outfit",0));
        for (int i=0; i<3; ++i) {
            const unsigned v=prefs.getUInt(mixKey[i],100);
            ui.mixLevels[i]=v<=100 ? v : 100;
        }
        ui.muted=prefs.getBool("muted",false);
        const unsigned stored=prefs.getUInt("volume",100);
        if (stored>=1 && stored<=100) ui.volume=stored;
        ui.music=prefs.getBool("music",true);
        ui.difficulty=prefs.getUInt("mode",0)%3;
    }
    formatDay(ui);
    // Align the first rollover to the local compile time, without network setup.
    const char* stamp=__TIME__;
    dayStart=millis()-1000u*(3600*atoi(stamp)+60*atoi(stamp+3)+atoi(stamp+6));
    Sound::volume(ui.volume);
    Sound::channels(ui.mixLevels[0],ui.mixLevels[1],ui.mixLevels[2]);
    ui.audio=Sound::begin();
    Sound::mute(ui.muted);
    if (!ui.audio) Serial.println("Audio unavailable");
    if (!saving) Serial.println("Progress will only be kept in RAM");
}

void Session::updateTimers(uint32_t now) {
    if (ui.spinning && now-ui.spinStart>=2400) {
        ui.spinning=false;
        dirty=true;
        cue(Fx::Reward);
    }
    if (!ui.daily && !ui.spinning && now-dayStart>=86400000u) {
        dayStart+=86400000u;
        if (ui.day<LastDay) ++ui.day;
        formatDay(ui);
        persist();
        dirty=true;
    }
    if (ui.notice && now-ui.noticeStart>=2100) {
        ui.notice=0;
        dirty=true;
    }
}

void Session::tick() {
    int x,y;
    bool down=Board::touch(x,y);
    uint32_t now=millis();
    updateTimers(now);
    input(down,x,y,now);
    const bool playing=ui.page==Page::World || ui.page==Page::Tutorial || ui.page==Page::Intro || ui.page==Page::Play || ui.page==Page::Result;
    unsigned requested=ui.music && !ui.muted && ui.page!=Page::Pause ?
        1+((playing ? game.level : ui.level)-1)/10 : 0;
    if (ui.page==Page::Map && requested) requested=1+ui.mapPage;
    if (requested!=region) {
        region=requested;
        Sound::music(region);
    }
    if (!ui.volumeOpen && ui.page==Page::Play && game.duration && now-ui.phaseStart>=game.duration)
        advance(now);

    // Poll touch between animations, including the idle glow of specials.
    uint32_t interval=0;
    if (ui.page==Page::Play) {
        if (game.duration) interval=20;
        else if (ui.selected<0 && !ui.booster && now-ui.lastInput>=6500) interval=45;
        else interval=game.moves<5 ? 60 : 75;
    } else if (ui.page==Page::Title) interval=65;
    else if (ui.page==Page::Map || ui.page==Page::Intro || ui.page==Page::World ||
             ui.page==Page::Tutorial) interval=60;
    else if (ui.page==Page::Wheel) interval=ui.spinning ? 30 : 85;
    else if (ui.page==Page::Rewards || ui.page==Page::Chests) interval=85;
    else if (ui.page==Page::Result && game.phase==Phase::Won) interval=40;

    // Give the GT911 two more polls before blocking on a frame transfer.
    if (origin>=0 && held && now-ui.lastInput<18) { delay(1); return; }
    if (dirty || (!ui.volumeOpen && interval && now-lastDraw>=interval)) {
        dirty=false;
        lastDraw=now;
        render(Board::pixels(),game,ui,(ui.volumeOpen || ui.page==Page::Pause) ? pausedAt : now);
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
    sim.worlds=sim.tutorials=UINT32_MAX;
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
    restore(saved,30,2ULL | (3ULL<<58));
    if (saved.level!=31 || saved.stars[0]!=2 || saved.stars[29]!=3 || saved.stars[30])
        return "star migration";
    ui.day=10000;
    formatDay(ui);

    tap(30,30);
    if (ui.page!=Page::Guide) return "guide did not open";
    tap(397,216);
    if (ui.music) return "music toggle";
    tap(84,216);
    if (!ui.guideTools) return "tools guide";
    tap(240,216);
    if (ui.page!=Page::Title) return "guide did not close";
    tap(450,30);
    if (!ui.volumeOpen || ui.volumePercent()!=100) return "speaker panel";
    tap(407,127);
    if (ui.volume!=100) return "maximum volume";
    tap(73,127);
    if (ui.volume!=95) return "lower volume";
    tap(240,127);
    if (ui.volume!=50 || sim.draggingVolume) return "volume midpoint";
    tap(108,199);
    if (!ui.muted || ui.volumePercent() || ui.volume!=50) return "mute toggle";
    tap(108,199);
    if (ui.volumePercent()!=50) return "unmute level";
    tap(240,199);
    if (!ui.music || ui.volume!=50) return "panel music";
    sim.input(true,240,127,now);
    sim.input(true,460,239,now+=30);
    if (ui.volumePercent()!=100 || !ui.volumeOpen) return "volume drag high";
    sim.input(true,141,127,now+=30);
    if (ui.volumePercent()!=5) return "volume drag step";
    sim.input(true,10,10,now+=30);
    sim.input(false,10,10,now+=30);
    ++gestures;
    if (!ui.muted || ui.volume!=50 || sim.draggingVolume) return "volume drag low";
    tap(108,199);
    tap(407,127);
    if (ui.volumePercent()!=55) return "raise volume";
    tap(372,199);
    if (ui.volumeOpen || ui.page!=Page::Title) return "close volume";
    tap(159,246);
    if (ui.page!=Page::Map || ui.mapPage) return "map did not open";
    tap(mapX(1),mapY(1));
    if (ui.page!=Page::Map || ui.level!=1) return "locked map node";
    tap(452,144);
    tap(452,144);
    if (ui.mapPage!=2) return "third map page";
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
    tap(339,235);
    if (!ui.volumeOpen || ui.volumePercent()!=55) return "board speaker";
    now+=1200;
    tap(240,127);
    tap(11,11);
    if (ui.volumeOpen || ui.volumePercent()!=50 || now-ui.phaseStart!=96 ||
        ui.page!=Page::Play || g.phase!=Phase::Mix || ui.selected!=-1 || sim.origin!=-1)
        return "volume stole board contact or time";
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
    if (g.phase!=Phase::Ready || ui.selected!=a || ui.dragX!=4) return "drag preview";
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
    tap(159,246);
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
    tap(159,246);
    for (int i=0; i<20; ++i) tap(452,144);
    if (ui.mapPage!=19) return "last map page";
    tap(mapX(9),mapY(9));
    if (ui.page!=Page::Intro || g.level!=Levels || g.goal) return "final level preview";
    tap(84,216);
    if (ui.page!=Page::Map || ui.mapPage!=19) return "map page lost";

    tap(52,29);
    tap(321,246);
    if (ui.page!=Page::Rewards) return "rewards hub";
    tap(418,30);
    tap(389,121);
    if (ui.page!=Page::Calendar || ui.day!=10001) return "calendar";
    tap(91,121);
    tap(62,30);
    tap(240,106);
    tap(354,182);
    const unsigned balance=ui.coins;
    if (!ui.spinning || ui.lastSpin!=ui.day || ui.prize!=1) return "wheel spin";
    sim.dayStart=now;
    sim.updateTimers(now+=2500);
    tap(354,182);
    if (ui.spinning || ui.coins!=balance) return "duplicate spin";
    tap(62,30);
    tap(386,106);
    tap(94,210);
    if (ui.inventory[0]!=1 || ui.coins+15!=balance) return "hammer purchase";
    tap(62,30);
    tap(240,207);
    if (ui.difficulty!=1) return "hard mode switch";
    tap(94,207);
    tap(146,223);
    if (!ui.achievePage) return "achievements";
    tap(62,30);
    tap(94,106);
    if (!ui.daily || ui.page!=Page::Intro || g.difficulty) return "daily challenge";
    tap(84,216);
    if (ui.daily || ui.page!=Page::Rewards) return "daily back";
    for (int i=0; i<5; ++i) ui.stars[i]=1;
    tap(386,207);
    tap(240,217);
    if (ui.chests!=1 || ui.inventory[0]!=2) return "chest reward";
    // Exercise sound channels without publishing anything to the audio task.
    tap(62,30);
    tap(62,30);
    tap(450,30);
    tap(119,65);
    if (!ui.mixOpen || !ui.volumeOpen) return "mixer panel";
    tap(170,86);
    tap(290,138);
    tap(410,190);
    if (ui.mixLevels[0]!=0 || ui.mixLevels[1]!=50 || ui.mixLevels[2]!=100)
        return "independent volume";
    tap(240,235);
    tap(372,199);
    if (ui.volumeOpen || ui.mixOpen) return "mixer close";

    sim.worlds=sim.tutorials=0;
    ui.coins=4;
    ui.difficulty=0;
    sim.open(101,now);
    if (ui.page!=Page::World) return "chapter card";
    tap(240,235);
    tap(175,157);
    tap(240,216);
    if (ui.page!=Page::Intro || !ui.notice || ui.coins!=4) return "starter denied";
    ui.coins=30;
    tap(240,216);
    if (!settle() || ui.coins!=25 || ui.page!=Page::Tutorial || g.loadout!=1)
        return "paid start tutorial";
    auto drag = [&](int start,int dx,int dy) {
        const int px=28+36*(start%8), py=28+36*(start/8);
        sim.input(true,px,py,now);
        sim.input(true,px+dx,py+dy,now+=16);
        sim.input(false,px+dx,py+dy,now+=16);
        ++gestures;
    };
    int first=g.hintA, second=g.hintB;
    drag(first,second-first==1 ? 10 : 2,second-first==8 ? 10 : -2);
    if (ui.page!=Page::Play || g.phase!=Phase::Swap || g.from!=unsigned(first) ||
        g.to!=unsigned(second) || !settle()) return "short tutorial swipe";
    sim.open(1,now,false);
    sim.tutorials=UINT32_MAX;
    if (!settle()) return "drag fixture";
    drag(9,4,3);
    if (g.phase!=Phase::Ready || ui.selected!=9) return "tap jitter";
    tapCell(9);
    const int dx[]={15,-15,0,0}, dy[]={0,0,15,-15};
    const unsigned targets[]={28,26,35,19};
    for (int i=0; i<4; ++i) {
        sim.open(1,now,false);
        if (!settle()) return "swipe fixture";
        sim.input(true,136,136,now);
        sim.input(true,136+dx[i],136+dy[i],now+=16);
        if (g.phase!=Phase::Swap || g.from!=27 || g.to!=targets[i]) return "early swipe";
        sim.input(false,136+dx[i],136+dy[i],now+=16);
        ++gestures;
    }
    sim.open(1,now,false);
    if (!settle()) return "last move fixture";
    g.goal=999999;
    g.moves=1;
    tapCell(g.hintA);
    tapCell(g.hintB);
    if (!settle() || ui.page!=Page::Result || g.recorded || g.phase!=Phase::Lost)
        return "continue offer";
    tap(240,172);
    if (ui.page!=Page::Play || !g.continued || g.moves!=5 || ui.coins) return "continue";
    g.goal=10;
    tapCell(g.hintA);
    tapCell(g.hintB);
    for (int i=0; i<120 && !g.bonus && g.duration; ++i) sim.advance(now+=g.duration);
    if (!g.bonus) return "skip fixture";
    tap(154,226);
    if (ui.page!=Page::Result || g.phase!=Phase::Won || !g.recorded) return "skip bonus";
    ui.achievements=3;
    ui.page=Page::Stats;
    tap(336,223);
    if (ui.outfit!=1) return "outfit unlock";
    tap(336,223);
    if (ui.outfit) return "outfit wrap";

    // Move a completed legacy campaign into the expanded star array.
    uint8_t old[188]{};
    old[99]=3;
    old[100]=100;
    old[108]=27;
    if (!migrate(old,ui) || ui.unlocked!=101 || ui.stars[99]!=3 || ui.stars[100] ||
        ui.coins!=27) return "100 level migration";
    return nullptr;
}
#endif
}  // namespace App
