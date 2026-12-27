// Developer-only AMW v1 interface. No tests run at boot or on discovery.
#if SUGAR_RUSH_TESTS

#include "workshop.h"
#include "app.h"
#include "board.h"
#include "screen.h"
#include "sound.h"
#include "engine_checks.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <esp_app_desc.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <esp_rom_crc.h>

namespace Workshop {
namespace {
bool panelReady;
char announcement[384];
uint32_t lastReady;

const char* health(JsonObject metrics) {
    const bool touch = panelReady && Board::touchOnline();
    metrics["panel_ready"] = panelReady;
    metrics["gt911"] = touch;
    metrics["settings"] = App::storageReady();
    metrics["free_psram"] = ESP.getFreePsram();
    metrics["min_heap"] = ESP.getMinFreeHeap();
    if (!panelReady || !Board::pixels()) return "Display, touch or framebuffer initialization failed";
    if (!touch) return "GT911 product ID read failed";
    if (!App::storageReady()) return "Game preferences unavailable";
    return nullptr;
}

// Exercise real drawing code in separate PSRAM. No LCD transfers or changes
// to the displayed game. Complementary fills expose incomplete frame redraws.
const char* checkFrames(uint16_t* buf, JsonObject metrics) {
    constexpr size_t count = 480*272;
    constexpr size_t bytes = count*sizeof(uint16_t);
    Game g{};
    Screen ui;
    ui.audio = true;
    sr_start(&g,1,0x12345678);
    sr_step(&g);
    uint32_t seen[144]{};
    unsigned frames = 0;
    auto draw = [&](Page page, uint32_t now) {
        if (frames == sizeof(seen)/sizeof(seen[0])) return false;
        ui.page = page;
        uint32_t checksum = 0;
        for (int pass=0; pass<2; ++pass) {
            buf[0] = 0x256a;
            buf[count+1] = 0xac12;
            memset(buf+1,pass ? 0xff : 0,bytes);
            render(buf+1,g,ui,now);
            if (buf[0]!=0x256a || buf[count+1]!=0xac12) return false;
            uint32_t current = esp_rom_crc32_le(0,reinterpret_cast<uint8_t*>(buf+1),bytes);
            if (pass && current!=checksum) return false;
            checksum = current;
            delay(1);
        }
        for (unsigned i=0; i<frames; ++i) if (seen[i]==checksum) return false;
        seen[frames++] = checksum;
        metrics["scenes"] = frames;
        return true;
    };
    if (!draw(Page::Title,100) || !draw(Page::Guide,100)) return "Title or guide redraw";
    if (!draw(Page::Play,100) || !draw(Page::Play,6800)) return "Board or hint redraw";
    metrics["board_crc"] = seen[2];
    ui.volumeOpen=true;
    if (!draw(Page::Title,100)) return "Full volume redraw";
    ui.volume=50;
    if (!draw(Page::Title,100) || !draw(Page::Play,100)) return "Volume slider redraw";
    ui.muted=true;
    if (!draw(Page::Play,100)) return "Muted volume redraw";
    ui.mixOpen=true;
    ui.mixLevels[0]=35;
    ui.mixLevels[2]=70;
    if (!draw(Page::Play,100)) return "Mixer redraw";
    ui.mixOpen=ui.volumeOpen=ui.muted=false;
    ui.volume=100;
    if (!draw(Page::Pause,100)) return "Pause redraw";
    if (!sr_swap(&g,g.hintA,g.hintB) || !draw(Page::Play,g.duration/2)) return "Swap redraw";
    sr_step(&g);
    if (g.phase!=Phase::Clear || !draw(Page::Play,g.duration/2)) return "Clear redraw";
    sr_step(&g);
    if (g.phase!=Phase::Fall || !draw(Page::Play,g.duration/2)) return "Gravity redraw";
    g.duration = 0;
    g.phase = Phase::Won;
    if (!draw(Page::Result,100)) return "Win redraw";
    g.phase = Phase::Lost;
    if (!draw(Page::Result,100)) return "Loss redraw";

    // Check actual states from the assembly, including both halves of a
    // flight. Decode the pair before rendering so a missing effect fails.
    EngineChecks::fixture(g,EngineChecks::cells({0,2,8,9}));
    if (!EngineChecks::exchange(g,2,1) || g.born[1]!=EngineChecks::Fin ||
        !draw(Page::Play,g.duration*2/3)) return "Fin creation redraw";
    sr_step(&g);
    if (!draw(Page::Play,g.duration/2)) return "New power falling";
    const int types[] = {1,3,4,5};
    for (int a : types) for (int b : types) {
        if (a>b) continue;
        EngineChecks::fixture(g,EngineChecks::cells({4,21,26,27,37,49}));
        g.power[26]=a;
        g.power[27]=b;
        if (a==5) g.tiles[26]=0;
        if (b==5) g.tiles[27]=0;
        if (!EngineChecks::exchange(g,26,27) || g.combo!=unsigned(a*10+b) ||
            !draw(Page::Play,g.duration/2)) return "Combo redraw";
        if (g.combo==34 && !draw(Page::Play,g.duration*3/4)) return "Fin impact redraw";
    }
    // Use actual layouts across all twenty regions and the same board in
    // the preview and in play. Check live counters, map medals and tools.
    ui.guideTools = true;
    if (!draw(Page::Guide,100)) return "Booster guide redraw";
    ui.unlocked = 197;
    for (unsigned i=0; i<ui.unlocked-1; ++i) ui.stars[i]=1+i%3;
    for (ui.mapPage=0; ui.mapPage<Levels/10; ++ui.mapPage)
        if (!draw(Page::Map,100)) return "Level map redraw";
    ui.mapPage=19;
    for (unsigned level : {8u,16u,19u,36u,41u,51u,61u,71u,81u,100u,30u}) {
        sr_start(&g,level,0x01234567);
        ui.level = level;
        if (!draw(Page::Intro,800)) return "Goal preview redraw";
        sr_step(&g);
        if (!draw(Page::Play,300)) return "Objective board redraw";
    }
    g.moves = 4;
    if (!draw(Page::Play,100) || !draw(Page::Play,450)) return "Low moves pulse";
    ui.booster = Hammer;
    if (!draw(Page::Play,100)) return "Hammer toolbar";
    ui.booster = Switch;
    if (!draw(Page::Play,100)) return "Switch toolbar";
    ui.booster = 0;
    if (!sr_boost(&g,Hammer,18,0) || g.hit[18]!=Thick ||
        !draw(Page::Play,g.duration/2)) return "Frost impact redraw";
    EngineChecks::fixture(g);
    g.phase = Phase::Fall;
    g.score = g.goal;
    g.moves = 5;
    sr_step(&g);
    if (g.phase!=Phase::Bonus || !draw(Page::Play,400)) return "Victory beam redraw";
    ui.day=10000;
    strcpy(ui.date,"2027-05-18");
    ui.coins=70;
    for (Page page : {Page::Rewards,Page::Shop,Page::Stats,Page::Wheel,Page::Calendar,Page::Chests})
        if (!draw(page,100)) return "Rewards menu redraw";
    ui.achievePage=true;
    if (!draw(Page::Stats,100)) return "Badges redraw";
    ui.spinning=true;
    if (!sr_spin(&ui,1) || !draw(Page::Wheel,750)) return "Wheel animation";
    ui.spinning=false;
    if (!draw(Page::Wheel,2500)) return "Spin outcome";
    sr_start(&g,51,42);
    sr_step(&g);
    ui.selected=2;
    ui.dragX=16;
    if (!draw(Page::Play,300)) return "Drag preview";
    ui.selected=-1;
    ui.dragX=0;
    g.paid=1;
    g.phase=Phase::Fall;
    sr_step(&g);
    if (g.phase!=Phase::Belt || !draw(Page::Play,165)) return "Conveyor redraw";
    for (unsigned level : {101u,111u,121u,134u,141u,151u,161u,179u,181u,200u}) {
        sr_start(&g,level,149);
        ui.level=level;
        ui.outfit=(level/10)%5;
        ui.loadout=1+level%3;
        ui.phaseStart=0;
        if (!draw(Page::World,900) || !draw(Page::Intro,800)) return "Arrival or starter panel";
        sr_step(&g);
        if (!draw(Page::Play,420) || !draw(Page::Tutorial,840)) return "Adventure board or lesson";
    }
    g.phase=Phase::Lost;
    g.moves=0;
    if (!draw(Page::Result,500)) return "Near miss redraw";
    return nullptr;
}

const char* rendering(JsonObject metrics) {
    auto buf = static_cast<uint16_t*>(heap_caps_malloc(
        (480*272+2)*sizeof(uint16_t),MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!buf) return "No scratch framebuffer in PSRAM";
    const char* failure = checkFrames(buf,metrics);
    heap_caps_free(buf);
    return failure;
}

const char* controls(JsonObject metrics) {
    unsigned gestures = 0;
    const char* failure = App::checkControls(gestures);
    metrics["gestures"] = gestures;
    return failure;
}

const char* audio(JsonObject metrics) {
    unsigned effects = 0, peak = 0;
    Sound::MusicCheck music;
    const char* failure = Sound::checkEffects(effects,peak,&music);
    metrics["effects"] = effects;
    metrics["peak"] = peak;
    if (!failure) {
        metrics["min_intro_rms"]=music.minIntroRms;
        metrics["master_pct"]=music.masterPercent;
        metrics["music_pct"]=music.musicPercent;
        metrics["themes"]=20;
        metrics["channels"]=3;
        metrics["voices"]=5;
        metrics["volume_ramp"]=true;
    }
    return failure;
}

template<const char* (*check)()>
const char* engine(JsonObject) { return check(); }

// Keep the complete campaign within the 16-command AMW suite limit.
const char* terrain(JsonObject metrics) {
    if (auto failure=EngineChecks::terrain()) return failure;
    const char* failure=EngineChecks::mechanics();
    metrics["mechanics"]=!failure;
    return failure;
}

const char* boosters(JsonObject metrics) {
    if (auto failure=EngineChecks::boosters()) return failure;
    const char* failure=EngineChecks::rewards();
    metrics["rewards"]=!failure;
    return failure;
}

const char* playthrough(JsonObject metrics) {
    const char* failure=EngineChecks::playthrough();
    if (!failure) metrics["levels"]=Levels;
    return failure;
}

// One registry for both discovery and execution. All requests take {}.
struct Check {
    const char* name;
    const char* (*run)(JsonObject);
};
constexpr Check checks[] = {
    {"health",health},
    {"deals",engine<EngineChecks::deals>},
    {"swaps",engine<EngineChecks::swaps>},
    {"matches",engine<EngineChecks::matches>},
    {"powers",engine<EngineChecks::powers>},
    {"combos",engine<EngineChecks::combos>},
    {"chains",engine<EngineChecks::chains>},
    {"gravity",engine<EngineChecks::gravity>},
    {"outcomes",engine<EngineChecks::outcomes>},
    {"terrain",terrain},
    {"objectives",engine<EngineChecks::objectives>},
    {"boosters",boosters},
    {"playthrough",playthrough},
    {"controls",controls},
    {"render",rendering},
    {"audio",audio}
};

bool validId(JsonString id) {
    if (id.size()!=36) return false;
    for (int i=0; i<36; ++i) {
        char c = id.c_str()[i];
        if (i==8 || i==13 || i==18 || i==23) {
            if (c!='-') return false;
        } else if (!(c>='0' && c<='9') && !(c>='a' && c<='f')) return false;
    }
    return true;
}

void request(const char* line) {
    // Reject trailing input. ArduinoJson stops at the first closing brace.
    struct Reader {
        const char* next;
        int read() { return *next ? static_cast<unsigned char>(*next++) : -1; }
    } input{line};
    JsonDocument req;
    if (deserializeJson(req,input,DeserializationOption::NestingLimit(3)) ||
        input.next[strspn(input.next," \t\r")] || !req["amw"].is<int>() ||
        req["amw"]!=1 || req["command"]!="test") return;
    const auto id = req["id"].as<JsonString>();
    if (!validId(id)) return;

    JsonDocument reply;
    reply["amw"] = 1;
    reply["id"] = id.c_str();
    auto metrics = reply["metrics"].to<JsonObject>();
    const char* failure = "Unknown test or invalid parameters";
    const uint32_t start = micros();
    const auto params = req["params"].as<JsonObjectConst>();
    const auto name = req["name"].as<JsonString>();
    bool skipped = false;
    if (!params.isNull() && !params.size() && !name.isNull() && req.size()==5) {
        for (const auto& test : checks) {
            if (name.size()==strlen(test.name) && !memcmp(name.c_str(),test.name,name.size())) {
                if (test.run==audio && !panelReady) {
                    skipped = true;
                    failure = "Board startup stopped before audio initialization";
                } else {
                    failure = test.run(metrics);
                }
                break;
            }
        }
    }
    metrics["elapsed_us"] = uint32_t(micros()-start);
    metrics["free_heap"] = ESP.getFreeHeap();
    reply["status"] = skipped ? "skipped" : (failure ? "failed" : "passed");
    if (failure) reply["message"] = failure;
    char output[512];
    if (!reply.overflowed() && measureJson(reply)<sizeof output) {
        serializeJson(reply,output,sizeof output);
        Serial.println(output);
    }
}
}  // namespace

void begin(bool ready) {
    panelReady = ready;
    char build[13], boot[9];
    const auto hash = esp_app_get_description()->app_elf_sha256;
    for (int i=0; i<6; ++i) snprintf(build+2*i,3,"%02x",unsigned(hash[i]));
    snprintf(boot,sizeof boot,"%08lx",static_cast<unsigned long>(esp_random()));
    JsonDocument info;
    info["amw"] = 1;
    info["type"] = "ready";
    info["firmware"] = "sugar-rush";
    info["build"] = build;
    info["boot"] = boot;
    auto names = info["tests"].to<JsonArray>();
    for (const auto& test : checks) names.add(test.name);
    serializeJson(info,announcement,sizeof announcement);
    lastReady = millis()-1000;
}

void poll() {
    static char line[1536];
    static size_t used = 0;
    static bool discard = false;
    static uint32_t lastByte = 0;
    // HWCDC can briefly report a disconnect between USB packets. The
    // inter-byte timeout below drops abandoned frames after reconnect.
    if (!Serial) return;
    const uint32_t now = millis();
    if (now-lastReady>=1000 && Serial.availableForWrite()>=int(strlen(announcement)+2)) {
        Serial.println(announcement);
        lastReady = now;
    }
    if (now-lastByte>2000) {
        used = 0;
        discard = false;
    }
    for (int n=0; n<256 && Serial.available(); ++n) {
        int b = Serial.read();
        if (b<0) break;
        lastByte = now;
        if (b=='\n') {
            line[used]=0;
            if (!discard && used) request(line);
            used=0;
            discard=false;
            break;
        }
        if (!b || used+1>=sizeof line) discard=true;
        else if (!discard) line[used++]=char(b);
    }
}
}  // namespace Workshop
#endif
