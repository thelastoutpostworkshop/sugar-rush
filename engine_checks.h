#pragma once

#include "engine.h"
#include <initializer_list>
#include <string.h>

// These checks only exercise the public assembly entry points on local boards.
namespace EngineChecks {

enum : uint8_t { Row = 1, Column = 2, Nova = 3, Fin = 4, Prism = 5 };
using Mask = uint64_t;
constexpr Mask board = (1ULL << 56) - 1;
constexpr Mask tile(int i) { return 1ULL << i; }

struct Guarded {
    uint32_t lo = 0x52ea91fc;
    Game game{};
    uint32_t hi = 0xb83adc65;
    bool intact() const { return lo == 0x52ea91fc && hi == 0xb83adc65; }
};

// Checks run sequentially. Keep one comparison copy off the loop stack.
inline const Game& remember(const Game& g) {
    static Game copy;
    copy = g;
    return copy;
}

inline Mask cells(std::initializer_list<unsigned> indices) {
    Mask mask = 0;
    for (unsigned i : indices) mask |= tile(i);
    return mask;
}

inline bool validTiles(const Game& g) {
    for (int i = 0; i < 56; ++i) {
        if (g.kind[i] > Generator || g.power[i] > Prism || g.tiles[i] > g.colors ||
            g.item[i] > 13 || g.fence[i] > 3 || g.armor[i] > 5 || g.glaze[i] > 2 ||
            g.feeder[i] > 3 || g.portals[i] > 56) return false;
        if (g.kind[i] == Cage) {
            if (!g.tiles[i] || g.item[i] || g.power[i]) return false;
        } else if (g.kind[i] != Open) {
            if (g.tiles[i] || g.power[i] || g.item[i]) return false;
        } else if ((g.tiles[i] == 0) != (g.power[i] == Prism)) {
            // Destroyed blockers leave an empty space until gravity runs.
            if (g.phase != Phase::Clear || g.tiles[i] || g.power[i] ||
                (g.hit[i] != Frost && g.hit[i] != Choc && g.hit[i] != Fruit &&
                 g.hit[i] != Chest && g.hit[i] != Gate)) return false;
        }
    }
    return true;
}

// Independent of assembly hint search. Prisms have no matching color.
inline bool matched(const uint8_t* t, const uint8_t* fence) {
    for (int i = 0; i < 56; ++i) {
        if (!t[i]) continue;
        if (i % 8 < 6 && t[i] == t[i+1] && t[i] == t[i+2] &&
            !((fence[i] | fence[i+1]) & 1)) return true;
        if (i < 40 && t[i] == t[i+8] && t[i] == t[i+16] &&
            !((fence[i] | fence[i+8]) & 2)) return true;
        if (i < 48 && i % 8 < 7 && t[i] == t[i+1] &&
            t[i] == t[i+8] && t[i] == t[i+9] && !fence[i] &&
            !(fence[i+8] & 1) && !(fence[i+1] & 2)) return true;
    }
    return false;
}

inline bool playable(const Game& g) {
    unsigned a = g.hintA, b = g.hintB;
    if (a >= 56 || b >= 56 || !validTiles(g) || matched(g.tiles,g.fence)) return false;
    unsigned distance = a > b ? a-b : b-a;
    if (distance != 8 && !(distance == 1 && a/8 == b/8)) return false;
    if (g.kind[a] || g.kind[b] || (g.fence[a < b ? a : b] & (distance == 1 ? 1 : 2))) return false;
    if (g.power[a] >= Fin || g.power[b] >= Fin || (g.power[a] && g.power[b])) return true;
    uint8_t trial[56];
    memcpy(trial, g.tiles, sizeof trial);
    trial[a] = g.tiles[b];
    trial[b] = g.tiles[a];
    return matched(trial,g.fence);
}

// A dead board. The sixth color is reserved for isolated test patterns.
inline void fixture(Game& g, Mask pattern = 0) {
    memset(&g, 0, sizeof g);
    g.rng = 0x12345678;
    g.level = 1;
    g.moves = 18;
    g.colors = 6;
    g.goal = 1300;
    g.star2 = 1500;
    g.star3 = 2000;
    g.boosters = 7;
    g.phase = Phase::Ready;
    for (int i = 0; i < 56; ++i)
        g.tiles[i] = (pattern & tile(i)) ? 6 : 1 + (2*(i/8) + i%8) % 5;
}

inline bool exchange(Game& g, int a, int b) {
    if (!sr_swap(&g, a, b) || g.phase != Phase::Swap) return false;
    sr_step(&g);
    return g.phase == Phase::Clear && g.moves == 17 && g.chain == 1;
}

// Validate each removal once. A birth cannot also consume its anchor.
// Any recorded flight must originate at a fired Fin and reach another cell.
inline bool clearState(const Game& g, Mask expected, unsigned births = 0) {
    if (g.phase != Phase::Clear || !g.duration || !g.chain) return false;
    unsigned removed = 0, created = 0, highest = 0;
    for (int i = 0; i < 56; ++i) {
        if (g.marked[i] != bool(expected & tile(i))) return false;
        if (g.born[i] > Prism || g.fired[i] > Prism) return false;
        if (g.born[i] && g.marked[i]) return false;
        if (g.fired[i] && !g.marked[i]) return false;
        if (g.target[i]) {
            int src = g.target[i]-1;
            if (src >= 56 || src == i || g.fired[src] != Fin || !g.marked[i]) return false;
        }
        if (g.fired[i] > highest) highest = g.fired[i];
        removed += g.marked[i];
        created += !!g.born[i];
    }
    unsigned multiplier = g.chain > 5 ? 5 : g.chain;
    return created == births && g.cleared == removed &&
           g.award == 10*removed*multiplier &&
           g.special == (highest ? highest : created ? 6u : 0u);
}

inline bool complete(const Game& g) {
    if (g.score < g.goal || g.remaining || g.bossHP || g.stage == 1) return false;
    for (auto count : g.left) if (count) return false;
    return true;
}

// Recount the board independently of the engine's objective tracker.
inline bool counts(const Game& g) {
    unsigned jelly = 0, frost = 0, fruit = 0, chocolate = 0;
    unsigned cages = 0, keys = 0, bombs = 0;
    for (int i = 0; i < 56; ++i) {
        jelly += g.jelly[i];
        // A temporary obstacle (armor 1) never adds an ice objective.
        if (g.kind[i] == Thick) frost += g.armor[i] > 2 ? g.armor[i] : 2;
        if (g.kind[i] == Frost && !g.armor[i]) ++frost;
        fruit += g.kind[i] == Fruit;
        chocolate += g.kind[i] == Choc;
        cages += g.kind[i] == Cage;
        keys += g.item[i] == 1;
        bombs += g.item[i] >= 2 && g.item[i] <= 11;
    }
    return g.left[JellyGoal] == jelly && g.left[FrostGoal] == frost &&
           g.left[FruitGoal] == fruit && g.left[ChocGoal] == chocolate &&
           g.left[CageGoal] == cages && g.left[KeyGoal] == keys && g.left[BombGoal] == bombs;
}

inline const char* deals() {
    Guarded storage;
    Game& g = storage.game;
    for (unsigned n = 0; n <= Levels+1; ++n) {
        unsigned level = !n ? 1 : n > Levels ? Levels : n;
        uint32_t seed = n * 1234567u;
        sr_start(&g, n, seed);
        if (!storage.intact()) return "deal buffer overrun";
        if (g.level != level || (g.colors != 5 && g.colors != 6) || !g.moves || g.moves > 80 ||
            !g.star2 || g.star2 >= g.star3 || g.boosters != 7) return "level settings";
        if (level == 1 && (g.goal != 750 || g.moves != 18 || g.colors != 5)) return "first level";
        if ((level <= 100 && (level <= 3) != bool(g.goal)) || complete(g) || !counts(g) ||
            memcmp(g.left, g.total, sizeof g.left)) return "campaign goals";
        if (g.quest > Rescue || g.required != g.remaining || g.gravity > 4 ||
            g.stage != unsigned(level > 190) || g.bossHP != g.bossMax ||
            g.bossHP != unsigned(level % 10 == 0 && level != 200)*10 ||
            g.turns || g.continued || g.loadout || g.attack) return "adventure settings";
        if (g.phase != Phase::Mix || !g.duration || !g.rng || g.score || g.combo ||
            g.stars || g.bonus || g.action || g.expired || g.paid || g.roundCleared ||
            g.roundCombos || g.roundChain || g.recorded) return "initial state";
        if ((level >= 31 && level <= 40 && !g.left[CageGoal] && !g.left[KeyGoal]) ||
            (level >= 41 && level <= 50 && (!g.portalIn || !g.portalOut)) ||
            (level >= 51 && level <= 60 && !g.beltStart) ||
            (level >= 61 && level <= 70 && !g.left[BombGoal]) ||
            (level >= 71 && level <= 80 && !memchr(g.fence,1,56) && !memchr(g.fence,2,56)) ||
            (level >= 81 && level <= 90 && !memchr(g.kind,Generator,56)) ||
            (level >= 91 && level <= 100 && (!g.gateColor || !memchr(g.kind,Gate,56))) ||
            (level >= 101 && level <= 110 && !memchr(g.honey,1,56)) ||
            (level >= 111 && level <= 120 && !memchr(g.item,12,56)) ||
            (level >= 121 && level <= 130 && !memchr(g.armor,3,56) &&
             !memchr(g.armor,4,56) && !memchr(g.armor,5,56)) ||
            (level >= 131 && level <= 140 && !g.gravity) ||
            (level >= 141 && level <= 150 && !memchr(g.item,13,56)) ||
            (level >= 151 && level <= 160 && g.quest != Glaze) ||
            (level >= 171 && level <= 180 && !memchr(g.feeder,1,56)) ||
            (level >= 181 && level <= 190 && g.quest != Rescue))
            return "chapter feature missing";
        unsigned portals = 0;
        for (auto exit : g.portals) portals += exit != 0;
        if (level >= 161 && level <= 170 && portals != 2) return "dual portal deal";
        for (int i = 0; i < 56; ++i)
            if (g.marked[i] || (g.kind[i] == Open && g.drop[i] != 7) ||
                (g.power[i] && g.quest != MakeCombo) || g.born[i] ||
                g.fired[i] || g.target[i] || g.hit[i] ||
                g.jelly[i] > 2 || (g.kind[i] && g.jelly[i]) ||
                (g.item[i] > 1 && g.item[i] < 11) || g.echo[i]) return "dirty deal";
        const Game& repeat = remember(g);
        sr_start(&g, n, seed);
        if (memcmp(&repeat, &g, sizeof g)) return "unstable seed";
        sr_step(&g);
        if (g.phase != Phase::Ready || g.duration || !playable(g)) return "unplayable deal";
    }
    // With no ordinary moves, a special swap must prevent a remix.
    for (int which = 0; which < 4; ++which) {
        fixture(g);
        if (which == 1) g.power[55] = Fin;
        if (which == 2) { g.power[55] = Prism; g.tiles[55] = 0; }
        if (which == 3) { g.power[54] = Column; g.power[55] = Nova; }
        g.phase = Phase::Fall;
        g.score = 70;
        sr_step(&g);
        if (g.phase != (which ? Phase::Ready : Phase::Mix) ||
            g.score != 70 || g.moves != 18 || !playable(g)) return "dead board or power hint";
    }
    return nullptr;
}

inline const char* swaps() {
    Game g{};
    sr_start(&g, 1, 42);
    if (sr_swap(&g, 0, 1)) return "input during mix";
    fixture(g);
    g.power[0] = Row;
    const Game& before = remember(g);
    const unsigned invalid[][2] = {{UINT32_MAX,0}, {55,56}, {7,8}, {8,7}, {9,9}, {10,12}, {0,9}};
    for (const auto& pair : invalid) {
        if (sr_swap(&g, pair[0], pair[1]) || memcmp(&g, &before, sizeof g))
            return "invalid swap changed state";
    }
    if (!sr_swap(&g, 0, 1) || g.phase != Phase::Swap || sr_swap(&g, 2, 3))
        return "swap input lock";
    sr_step(&g);
    if (g.phase != Phase::Reject || g.tiles[0] != before.tiles[1] ||
        g.tiles[1] != before.tiles[0] || g.power[1] != Row || g.power[0])
        return "missing rejection";
    sr_step(&g);
    if (g.phase != Phase::Ready || g.moves != before.moves || g.score != before.score ||
        g.rng != before.rng || memcmp(g.tiles, before.tiles, sizeof g.tiles) ||
        memcmp(g.power, before.power, sizeof g.power)) return "swap rollback";
    return nullptr;
}

inline const char* matches() {
    // Origin masks include the tile kept for each new power. Changing a
    // single marked bit, even at constant pop count, must fail the check.
    struct Shape { Mask pattern; int anchor; uint8_t kind; };
    const Shape shapes[] = {
        {cells({0,1,2}), -1, 0},
        {cells({26,27,28,29}), 26, Column},
        {cells({11,19,27,35}), 11, Row},
        {cells({26,27,28,19,35}), 27, Nova},
        {cells({26,27,28,35,43}), 27, Nova},
        {cells({27,28,29,35,43}), 27, Nova},
        {cells({18,19,26,27}), 18, Fin},
        {cells({24,25,26,27,28}), 24, Prism},
        {cells({11,19,27,35,43}), 11, Prism}
    };
    Guarded storage;
    Game& g = storage.game;
    unsigned prior = 0;
    for (const auto& shape : shapes) {
        fixture(g, shape.pattern);
        g.phase = Phase::Fall;
        g.chain = prior++;
        g.score = 100;
        sr_step(&g);
        const int anchor = shape.anchor;
        Mask cleared = shape.pattern;
        if (anchor >= 0) {
            if (g.born[anchor] != shape.kind || g.power[anchor]) return "wrong created power";
            cleared &= ~tile(anchor);
        }
        if (!clearState(g, cleared, !!shape.kind) || g.chain != prior || g.moves != 18 ||
            g.score != 100+g.award || g.combo) return "match mask or multiplier";
        if (anchor < 0) continue;
        int dst = anchor;
        for (int i = anchor+8; i < 56; i += 8) if (g.marked[i]) dst += 8;
        sr_step(&g);
        if (!storage.intact() || g.phase != Phase::Fall || !validTiles(g) ||
            g.power[dst] != shape.kind || g.tiles[dst] != (shape.kind == Prism ? 0 : 6))
            return "birth lost during fall";
    }

    fixture(g, cells({0,1,2,3,46,47,54,55}));
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.born[0] != Column || g.born[46] != Fin ||
        !clearState(g, cells({1,2,3,47,54,55}), 2)) return "independent power groups";

    // Flood the entire queue. The one overlapping group must leave one Prism.
    fixture(g, board);
    g.phase = Phase::Fall;
    sr_step(&g);
    if (!storage.intact() || g.born[0] != Prism || !clearState(g, board ^ tile(0), 1))
        return "full-board group or queue bounds";

    // In either drag direction, the only swapped tile in the square is 1.
    for (int from : {1,2}) {
        fixture(g, cells({0,2,8,9}));
        if (!exchange(g, from, 3-from) || g.born[1] != Fin ||
            !clearState(g, cells({0,8,9}), 1)) return "swapped square anchor";
    }
    return nullptr;
}

// Compute footprints by coordinates, independently of the engine's walks.
// Subtracting both coordinates also catches accidental row wrapping.
inline Mask footprint(int center, unsigned effect) {
    Mask mask = 0;
    for (int i = 0; i < 56; ++i) {
        int x = i%8 - center%8, y = i/8 - center/8;
        if (x < 0) x = -x;
        if (y < 0) y = -y;
        if ((effect == Row && !y) || (effect == Column && !x) ||
            (effect == Nova && x <= 1 && y <= 1) || (effect == 11 && (!x || !y)) ||
            (effect == 13 && (x <= 1 || y <= 1)) || (effect == 33 && x <= 2 && y <= 2))
            mask |= tile(i);
    }
    return mask;
}

inline unsigned family(unsigned power) { return power == Column ? unsigned(Row) : power; }

// Build the expected mask from the flight log, never from the random seed.
// A delivered Beam or Nova must fire at its destination.
inline bool flights(const Game& g, Mask sources, unsigned expected, unsigned cargo, Mask& mask) {
    unsigned count = 0;
    Mask senders = 0;
    for (int i = 0; i < 56; ++i) if (g.target[i]) {
        int src = g.target[i]-1;
        if (src >= 56 || !(sources & tile(src)) || (sources & tile(i))) return false;
        if (cargo && family(g.fired[i]) != family(cargo)) return false;
        senders |= tile(src);
        mask |= tile(i);
        if (cargo) mask |= footprint(i, g.fired[i]);
        ++count;
    }
    return count == expected && senders == sources;
}

inline const char* powers() {
    Guarded storage;
    Game& g = storage.game;
    // An ordinary three activates an existing power instead of creating one.
    for (int center : {0,27}) {
        Mask run = center ? cells({26,27,28}) : cells({0,1,2});
        for (uint8_t kind : {Row, Column, Nova}) {
            fixture(g, run);
            g.power[center] = kind;
            g.phase = Phase::Fall;
            sr_step(&g);
            if (!storage.intact() || g.fired[center] != kind || g.combo ||
                !clearState(g, run | footprint(center,kind))) return "single power footprint";
        }
    }
    for (int from : {26,27}) {
        fixture(g);
        g.power[26] = Fin;
        Mask hits = cells({26,27});
        if (!exchange(g, from, 53-from) || g.combo || g.fired[27] != Fin ||
            !flights(g, tile(27), 1, 0, hits) || hits == cells({26,27}) ||
            !clearState(g, hits)) return "single Fin target";

        fixture(g, cells({3,27,42,55}));
        g.tiles[26] = 0;
        g.power[26] = Prism;
        if (!exchange(g, from, 53-from) || g.combo || g.fired[27] != Prism ||
            !clearState(g, cells({3,26,27,42,55}))) return "single Prism color";
    }
    return storage.intact() ? nullptr : "power buffer overrun";
}

inline const char* combos() {
    Guarded storage;
    Game& g = storage.game;
    // Both Beam orientations participate. Reverse the actual drag as well
    // as the encounter order. The center follows the drag destination.
    const uint8_t kinds[] = {Row, Column, Nova, Fin, Prism};
    const Mask remote = cells({5,40,55});
    for (uint8_t a : kinds) for (uint8_t b : kinds) {
        if (a > b) continue;
        unsigned code = 10*family(a) + family(b);
        for (int left : {0,26}) for (int direction : {0,1}) {
            int right = left+1;
            int from = left+direction, to = right-direction;
            Mask pair = tile(left) | tile(right);
            fixture(g, pair | remote);
            g.power[left] = a;
            g.power[right] = b;
            if (a == Prism) g.tiles[left] = 0;
            if (b == Prism) g.tiles[right] = 0;
            if (!exchange(g,from,to) || !storage.intact() || g.combo != code ||
                family(g.fired[right]) != family(a) || family(g.fired[left]) != family(b))
                return "combo dispatch or order";

            Mask hits = pair;
            switch (code) {
                case 11: case 13: case 33:
                    hits = footprint(to,code);
                    break;
                case 14: case 34:
                    if (!flights(g, tile(left), 1, a, hits)) return "Fin delivery";
                    break;
                case 44:
                    if (!flights(g, pair, 3, 0, hits)) return "double Fin targets";
                    break;
                case 15: case 35: case 45: {
                    // The partner moved right. Every tile of its color must
                    // fire, including matching tiles outside the first blast.
                    Mask converted = tile(right) | remote;
                    hits |= converted;
                    for (int i = 0; i < 56; ++i) if (converted & tile(i)) {
                        if (family(g.fired[i]) != family(a)) return "Prism conversion";
                        hits |= footprint(i, g.fired[i]);
                    }
                    if (a == Fin && !flights(g, converted, 4, 0, hits)) return "Prism Fin flights";
                    break;
                }
                case 55: hits = board; break;
                default: return "unknown combination";
            }
            if (!clearState(g, hits) || g.score != g.award) return "combo footprint or score";
        }
    }
    return nullptr;
}

inline const char* chains() {
    Guarded storage;
    Game& g = storage.game;
    // The first Beam reaches two column Beams. Both meet a second row
    // Beam, closing a cycle. A Nova on that row reaches a Fin below it.
    fixture(g, cells({26,27,28}));
    g.power[27] = g.power[9] = Row;
    g.power[25] = g.power[30] = Column;
    g.power[12] = Nova;
    g.power[20] = Fin;
    g.phase = Phase::Fall;
    sr_step(&g);
    Mask hits = footprint(27,Row) | footprint(9,Row) | footprint(25,Column) |
                footprint(30,Column) | footprint(12,Nova);
    if (!storage.intact() || g.combo || !flights(g,tile(20),1,0,hits) ||
        !clearState(g,hits) || g.score != g.award) return "recursive blast or double score";
    for (int i = 0; i < 56; ++i)
        if (g.fired[i] != g.power[i]) return "missed chained power";
    if (g.delay[27] || !g.delay[25] || !g.delay[30] ||
        g.delay[9] <= g.delay[25] || g.delay[9] <= g.delay[30] ||
        g.delay[12] <= g.delay[9] || g.delay[20] <= g.delay[12] ||
        g.stages != g.delay[20]) return "chain firing order";
    sr_step(&g);
    if (g.phase != Phase::Fall || !validTiles(g)) return "chain refill";
    for (uint8_t p : g.power) if (p) return "spent power survived";

    // A Prism swept indirectly clears the first remaining color.
    fixture(g, cells({26,27,28}));
    g.power[27] = Row;
    g.power[30] = Prism;
    g.tiles[30] = 0;
    g.phase = Phase::Fall;
    hits = footprint(27,Row);
    for (int i = 0; i < 56; ++i) if (g.tiles[i] == g.tiles[0]) hits |= tile(i);
    sr_step(&g);
    if (g.fired[30] != Prism || g.fired[27] != Row || !clearState(g,hits))
        return "chained Prism sweep";

    // An existing Beam fires through a freshly created survivor. The anchor
    // still has to settle as a new power and cannot be counted as a removal.
    fixture(g, cells({26,27,28,29}));
    g.power[29] = Row;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.fired[29] != Row || g.born[26] != Column ||
        !clearState(g,footprint(29,Row) ^ tile(26),1)) return "birth consumed by blast";
    sr_step(&g);
    if (!storage.intact() || g.power[26] != Column) return "protected survivor lost";
    return nullptr;
}

inline const char* gravity() {
    Game g{};
    fixture(g);
    g.phase = Phase::Clear;
    for (int i : {0,8,16,24,32,40,48, 1, 50, 19,35,51, 12,20,28,36,44}) g.marked[i] = 1;
    g.power[2] = Column;
    g.power[3] = Fin;
    g.power[4] = Prism;
    g.tiles[4] = 0;
    g.power[5] = Nova;
    const Game& before = remember(g);
    sr_step(&g);
    if (g.phase != Phase::Fall || !g.duration || !validTiles(g) || g.rng == before.rng)
        return "refill state";
    for (int x = 0; x < 8; ++x) {
        int holes = 0;
        for (int i = x; i < 56; i += 8) holes += before.marked[i];
        int dst = x;
        for (int j = 0; j < holes; ++j, dst += 8)
            if (g.drop[dst] != holes || g.power[dst]) return "new tile distance or power";
        for (int src = x; src < 56; src += 8) {
            if (before.marked[src]) continue;
            if (g.tiles[dst] != before.tiles[src] || g.power[dst] != before.power[src] ||
                g.drop[dst] != (dst-src)/8) return "survivor order or distance";
            dst += 8;
        }
    }
    return nullptr;
}

inline const char* outcomes() {
    // Swap 36 into 28, clearing 26..28. The tile at 18 drops beside two
    // matching neighbors at 24 and 25, forcing a cascade before any refill
    // can affect the outcome. The first match alone misses the low goal.
    for (Phase expected : {Phase::Won, Phase::Lost}) {
        Game g{};
        fixture(g, cells({26,27,36}));
        g.tiles[25] = g.tiles[24];
        g.moves = 1;
        g.goal = expected == Phase::Won ? 40 : 999999;
        if (!sr_swap(&g, 36, 28)) return "last move refused";
        sr_step(&g);
        if (g.phase != Phase::Clear || g.moves || g.score != 30) return "last move opening";
        for (int i = 0; i < 128 && (g.phase == Phase::Clear || g.phase == Phase::Fall); ++i)
            sr_step(&g);
        if (g.phase != expected || g.chain < 2 || g.score < 40 || g.moves || g.duration)
            return "last move outcome";
        const Game& ended = remember(g);
        if (sr_swap(&g, 0, 1)) return "input after result";
        sr_step(&g);
        if (memcmp(&g, &ended, sizeof g)) return "unstable result";
    }
    return nullptr;
}

inline void block(Game& g, int cell, Terrain kind) {
    g.kind[cell] = kind;
    g.tiles[cell] = g.power[cell] = 0;
    unsigned goal = kind == Fruit ? FruitGoal : kind == Choc ? ChocGoal : FrostGoal;
    if (kind != Gap) {
        g.left[goal] += kind == Thick ? 2 : 1;
        g.total[goal] = g.left[goal];
    }
}

inline const char* terrain() {
    Guarded storage;
    Game& g = storage.game;
    for (Terrain k : {Gap, Frost, Thick, Choc, Fruit}) {
        fixture(g);
        block(g, 27, k);
        g.power[26] = Fin;
        if (sr_swap(&g,26,27) || sr_swap(&g,27,26) || sr_boost(&g,Switch,26,27) ||
            g.boosters != 7 || g.moves != 18 || g.phase != Phase::Ready)
            return "terrain accepted a swap";
    }

    // Three in the middle. Orthogonal neighbors take a single hit. The
    // chocolate at 17 is diagonal and must not be affected.
    fixture(g, cells({26,27,28}));
    block(g, 19, Frost);
    block(g, 35, Thick);
    block(g, 29, Choc);
    block(g, 17, Choc);
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.phase != Phase::Clear || g.hit[19] != Frost || g.hit[35] != Thick ||
        g.hit[29] != Choc || g.hit[17] || g.kind[19] || g.kind[29] ||
        g.kind[35] != Frost || g.kind[17] != Choc || !counts(g)) return "terrain neighbor hit";
    sr_step(&g);
    if (!validTiles(g) || g.kind[35] != Frost || g.kind[17] != Choc)
        return "blocker refill";

    // One Beam crosses a gap and reaches a double layer from both sides.
    fixture(g, cells({26,27,28}));
    g.power[27] = Row;
    block(g, 29, Gap);
    block(g, 30, Thick);
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.kind[29] != Gap || g.hit[29] || g.kind[30] != Frost ||
        g.hit[30] != Thick || !g.marked[31] || !counts(g)) return "beam terrain hit";

    // The gap stays fixed. Fruit drops into the first vacancy, then leaves
    // the board once the final candy underneath is removed.
    fixture(g);
    block(g, 26, Fruit);
    block(g, 34, Gap);
    g.marked[42] = 1;
    g.phase = Phase::Clear;
    sr_step(&g);
    if (g.kind[26] || g.kind[34] != Gap || g.kind[42] != Fruit ||
        g.left[FruitGoal] != 1 || !validTiles(g)) return "fruit above exit";
    memset(g.marked,0,sizeof g.marked);
    g.marked[50] = 1;
    g.phase = Phase::Clear;
    sr_step(&g);
    if (g.kind[50] != Fruit || g.left[FruitGoal] != 1) return "fruit landing";
    sr_step(&g);
    if (g.phase != Phase::Clear || g.hit[50] != Fruit || g.left[FruitGoal] ||
        !counts(g) || !validTiles(g) || g.kind[34] != Gap) return "fruit collection";
    sr_step(&g);
    if (!g.tiles[50] || g.kind[50] || !counts(g)) return "fruit exit refill";

    // Corner chocolate has only two neighbors. A paid turn with no damage
    // allows exactly one spread, even if more than one cascade took place.
    fixture(g);
    block(g, 7, Choc);
    g.power[55] = Fin;
    g.turn = 1;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.phase != Phase::Grow || (g.grew != 7 && g.grew != 16) ||
        g.kind[g.grew-1] != Choc || g.left[ChocGoal] != 2 || !counts(g))
        return "chocolate growth";
    sr_step(&g);
    if (g.phase != Phase::Ready || !playable(g) || g.left[ChocGoal] != 2)
        return "chocolate spread twice";
    return storage.intact() ? nullptr : "terrain buffer overrun";
}

inline const char* objectives() {
    Guarded storage;
    Game& g = storage.game;
    // Collect two of three removed candies and peel one layer from each
    // covered spot. Jelly stays in place when the column above it falls.
    fixture(g, cells({26,27,28}));
    g.goal = 0;
    g.jelly[26] = 1;
    g.jelly[27] = 2;
    g.total[JellyGoal] = g.left[JellyGoal] = 3;
    g.total[6] = g.left[6] = 2;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.phase != Phase::Clear || g.left[6] || g.total[6] != 2 ||
        g.jelly[26] || g.jelly[27] != 1 || g.hit[26] != 1 || g.hit[27] != 1 ||
        g.left[JellyGoal] != 1 || g.total[JellyGoal] != 3) return "order or jelly progress";
    sr_step(&g);
    if (g.jelly[27] != 1 || !counts(g)) return "jelly moved with candy";

    // The nearby objective at 12 outranks a more distant Beam. Require the
    // Fin to fly there, not merely to clear it via a neighboring blast.
    for (bool frozen : {false, true}) {
        fixture(g);
        g.goal = 0;
        g.power[26] = Fin;
        g.power[55] = Row;
        if (frozen) block(g, 12, Frost);
        else g.jelly[12] = g.left[JellyGoal] = g.total[JellyGoal] = 1;
        if (!exchange(g,26,27) || g.target[12] != 28 || g.fired[55] ||
            g.hit[12] != (frozen ? int(Frost) : 1) || !complete(g) || !counts(g))
            return "Fin ignored objective";
    }

    // A high score cannot bypass any unfinished objective.
    for (unsigned i = 0; i <= BombGoal; ++i) {
        fixture(g);
        g.moves = g.goal = 0;
        g.score = 9999;
        g.left[i] = g.total[i] = 1;
        g.phase = Phase::Fall;
        sr_step(&g);
        if (g.phase != Phase::Lost || g.stars) return "incomplete objective won";
    }
    for (unsigned stars = 1; stars <= 3; ++stars) {
        fixture(g);
        g.moves = 0;
        g.score = stars == 1 ? g.goal : stars == 2 ? g.star2 : g.star3;
        g.phase = Phase::Fall;
        sr_step(&g);
        if (g.phase != Phase::Won || g.stars != stars) return "star threshold";
    }
    fixture(g);
    g.moves = 2;
    g.goal = 0;
    g.total[1] = 5;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.phase != Phase::Bonus || g.bonus != 2 || g.moves) return "missing victory bonus";
    sr_step(&g);
    if (g.phase != Phase::Clear) return "bonus clear";
    sr_step(&g);
    if (g.phase != Phase::Fall) return "bonus refill";
    for (int i = 0; i < 128 && g.phase != Phase::Won; ++i) sr_step(&g);
    if (g.phase != Phase::Won || !g.score || !g.stars || g.stars > 3 ||
        !storage.intact()) return "bonus finish";
    return nullptr;
}

inline const char* boosters() {
    Guarded storage;
    Game& g = storage.game;
    fixture(g);
    block(g, 4, Gap);
    block(g, 27, Fruit);
    block(g, 35, Thick);
    g.power[55] = Fin;
    g.power[18] = Prism;
    g.tiles[18] = 0;
    g.jelly[11] = 2;
    g.left[0] = g.total[0] = 2;
    if (sr_boost(&g, Hammer, 4, 0) || sr_boost(&g, Hammer, 27, 0) ||
        sr_boost(&g, Hammer, 56, 0) || sr_boost(&g, Switch, 7, 8) ||
        sr_boost(&g, Switch, 0, 2) || g.boosters != 7) return "illegal booster";
    if (!sr_boost(&g, Switch, 0, 1) || g.phase != Phase::Swap) return "free switch";
    sr_step(&g);
    if (g.phase != Phase::Fall || g.tiles[0] != 2 || g.tiles[1] != 1 ||
        g.moves != 18 || g.score || g.boosters != 5) return "nonmatching switch";
    sr_step(&g);
    if (g.phase != Phase::Ready || sr_boost(&g, Switch, 0, 1)) return "switch reused";
    if (!sr_boost(&g, Hammer, 35, 0) || g.phase != Phase::Clear ||
        g.kind[35] != Frost || g.hit[35] != Thick || g.boosters != 4 ||
        g.moves != 18 || !counts(g)) return "hammer impact";
    for (int i = 0; i < 128 && g.phase != Phase::Ready; ++i) sr_step(&g);
    if (g.phase != Phase::Ready || sr_boost(&g, Hammer, 35, 0)) return "hammer reused";
    const Game& before = remember(g);
    if (!sr_boost(&g, Shuffle, 0, 0) || g.phase != Phase::Mix || g.boosters ||
        g.score != before.score || g.moves != 18 || !playable(g) ||
        memcmp(g.kind, before.kind, sizeof g.kind) || memcmp(g.jelly, before.jelly, sizeof g.jelly) ||
        memcmp(g.left, before.left, sizeof g.left) || memcmp(g.power, before.power, sizeof g.power) ||
        !memcmp(g.tiles, before.tiles, sizeof g.tiles)) return "shuffle changed rules";
    sr_step(&g);
    if (g.phase != Phase::Ready || sr_boost(&g, Shuffle, 0, 0)) return "shuffle reused";
    sr_start(&g, 1, 42);
    return storage.intact() && g.boosters == 7 ? nullptr : "booster reset";
}

// Reuse the guarded mechanics board so the larger campaign state never
// puts two Game instances on the serial task's stack.
inline const char* adventure(Game& g) {
    struct Transfer { unsigned mode, dst, src; };
    const Transfer cases[] = {{1,27,35}, {2,27,28}, {3,27,26}, {4,26,34}, {4,27,19}};
    for (auto example : cases) {
        fixture(g);
        g.gravity = example.mode;
        g.phase = Phase::Clear;
        g.marked[example.dst] = 1;
        g.power[example.src] = Column;
        g.item[example.src] = 12;
        const auto color = g.tiles[example.src];
        sr_step(&g);
        if (g.phase != Phase::Fall || g.source[example.dst] != example.src+1 ||
            g.power[example.dst] != Column || g.tiles[example.dst] != color ||
            g.item[example.dst] != 12 || !validTiles(g)) return "directional fall";
    }
    sr_start(&g,161,31);
    if (g.portals[1] != 47 || g.portals[6] != 42) return "portal links";
    g.marked[46] = g.marked[41] = 1;
    g.phase = Phase::Clear;
    sr_step(&g);
    if (g.source[46] != 2 || g.source[41] != 7) return "second portal";

    fixture(g, cells({26,27,28,29}));
    g.phase = Phase::Fall;
    g.quest = MakeBeam;
    g.required = g.remaining = 2;
    g.bossMax = g.bossHP = 10;
    sr_step(&g);
    if (g.phase != Phase::Clear || g.remaining != 1 || g.bossHP != 9 ||
        g.born[26] != Column) return "creation quest or boss health";
    fixture(g);
    g.quest = MakeCombo;
    g.pairGoal = 13;
    g.remaining = g.required = 1;
    g.power[26] = Row;
    g.power[27] = Nova;
    if (!exchange(g,26,27) || g.combo != 13 || g.remaining) return "pair quest";

    fixture(g);
    block(g,27,Thick);
    g.armor[27] = g.left[FrostGoal] = g.total[FrostGoal] = 5;
    if (!sr_boost(&g,Hammer,27,0) || g.kind[27] != Thick || g.armor[27] != 4 ||
        g.left[FrostGoal] != 4 || !counts(g)) return "armored frosting";
    fixture(g);
    block(g,27,Frost);
    g.quest = Rescue;
    g.rescue[27] = g.remaining = g.required = 1;
    if (!sr_boost(&g,Hammer,27,0) || g.kind[27] || g.rescue[27] ||
        g.remaining || g.freed != 28 || !counts(g)) return "rescue impact";

    // A glaze edge paints all three matched cells. Mystery candies reveal
    // a surviving power or a removable shell without adding an ice goal.
    fixture(g,cells({26,27,28}));
    g.quest = Glaze;
    g.remaining = g.required = 55;
    memset(g.glaze,2,sizeof g.glaze);
    g.glaze[19] = 1;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.remaining != 52 || g.glaze[26] != 1 || g.glaze[27] != 1 ||
        g.glaze[28] != 1 || g.glaze[29] != 2) return "glaze edge";
    fixture(g,cells({26,27,28}));
    g.item[27] = 13;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.revealed != 28 || g.item[27] || (!g.born[27] && g.armor[27] != 1) ||
        !counts(g)) return "mystery outcome";

    // The third paid move drives feeders and one honey spread. An extra
    // scan must not run these machines twice on the same player action.
    fixture(g);
    g.level = 179;
    g.kind[27] = Cage;
    g.honey[27] = g.left[CageGoal] = g.total[CageGoal] = 1;
    g.item[10] = 12;
    const unsigned oldColor = g.tiles[10];
    g.feeder[1] = 1;
    g.feeder[2] = 2;
    g.feeder[3] = 3;
    g.item[15] = 8;
    g.left[BombGoal] = g.total[BombGoal] = 1;
    g.power[55] = Fin;
    g.turns = 2;
    g.paid = 1;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.turns != 3 || g.tiles[10] != oldColor%g.colors+1 ||
        g.left[CageGoal] != 2 || !counts(g)) return "honey or rainbow turn";
    if (!g.power[1] || g.item[2] != 11 || g.kind[3] != Frost || g.armor[3] != 1 ||
        g.left[BombGoal] != 2 || g.left[FrostGoal]) return "feeder payout";
    for (int n=0; n<128 && g.duration; ++n) sr_step(&g);
    if (g.phase != Phase::Ready || g.turns != 3 || !counts(g)) return "machine cycle repeated";

    // Isolate the finale transition, including the final boss and the
    // shared move allowance. Offline replays earn both stages in full.
    sr_start(&g,200,31);
    if (g.stage != 1 || g.bossHP) return "finale opening";
    g.moves = 7;
    g.remaining = g.goal = 0;
    memset(g.left,0,sizeof g.left);
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.phase != Phase::Stage) return "finale transition";
    for (unsigned n=0; n<8 && g.duration; ++n) sr_step(&g);
    if (g.stage != 2 || g.level != 200 || g.moves != 7 || g.bossHP != 10 ||
        g.phase != Phase::Ready || !playable(g)) return "finale carryover";
    return nullptr;
}

inline const char* mechanics() {
    Guarded storage;
    Game& g = storage.game;

    // A single wall splits a triple or square. At 27 the two horizontal
    // indices differ by more than one bit, so XOR cannot stand in for stride.
    for (unsigned wall : {1,2}) {
        fixture(g, wall == 1 ? cells({26,27,28}) : cells({19,27,35}));
        g.fence[27] = wall;
        g.power[55] = Fin;
        const int across = wall == 1 ? 28 : 35;
        if (sr_swap(&g,27,across) || sr_swap(&g,across,27) ||
            sr_boost(&g,Switch,27,across)) return "crossed fence";
        g.phase = Phase::Fall;
        sr_step(&g);
        if (g.phase != Phase::Ready || !playable(g)) return "line crossed fence";
        if (!sr_swap(&g,27,wall == 1 ? 35 : 28)) return "parallel swap blocked";
    }
    for (int edge : {18,19,26}) {
        fixture(g, cells({18,19,26,27}));
        g.fence[edge] = edge == 19 ? 2 : 1;
        g.power[55] = Fin;
        g.phase = Phase::Fall;
        sr_step(&g);
        if (g.phase != Phase::Ready || !playable(g)) return "square crossed fence";
    }
    // Equal colors on both sides still form two independent groups.
    fixture(g, cells({24,25,26,27,28,29,30,31}));
    g.fence[27] = 1;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.born[24] != Column || g.born[28] != Column ||
        !clearState(g,cells({25,26,27,29,30,31}),2)) return "groups merged across fence";
    fixture(g);
    g.fence[19] = 2;
    g.marked[27] = 1;
    g.phase = Phase::Clear;
    sr_step(&g);
    if (g.source[27] || g.source[19] != 20 || !validTiles(g)) return "gravity crossed fence";

    // Filling a portal exit and sliding into a pocket must preserve the
    // actual source, special and item, even after vertical packing.
    for (bool portal : {false,true}) {
        fixture(g);
        const int src = portal ? 10 : 18, dst = portal ? 45 : 27;
        if (portal) {
            g.portalIn = src+1;
            g.portalOut = dst+1;
            g.portals[src] = dst+1;
        } else {
            block(g,19,Frost);
        }
        uint8_t color = g.tiles[src];
        g.power[src] = Nova;
        g.item[src] = g.left[KeyGoal] = g.total[KeyGoal] = 1;
        g.marked[dst] = 1;
        g.phase = Phase::Clear;
        sr_step(&g);
        if (g.phase != Phase::Fall || g.source[dst] != src+1 || g.drop[dst] != dst/8-src/8 ||
            g.tiles[dst] != color || g.item[dst] != 1 || g.power[dst] != Nova ||
            !validTiles(g) || !counts(g)) return portal ? "portal transfer" : "diagonal transfer";
    }

    // A cage can join a match but cannot move. A chest and a gate must
    // remain solid until the last key and ordered color are collected.
    for (unsigned pending : {0,1}) {
        fixture(g, cells({26,27,28}));
        g.kind[27] = Cage;
        g.left[CageGoal] = g.total[CageGoal] = 1;
        g.kind[17] = Chest;
        g.kind[20] = Gate;
        g.tiles[17] = g.tiles[20] = 0;
        g.item[26] = 1;
        g.item[0] = pending;
        g.left[KeyGoal] = g.total[KeyGoal] = 1+pending;
        g.gateColor = 6;
        g.left[6] = g.total[6] = 3+pending;
        if (sr_swap(&g,27,28) || sr_swap(&g,16,17) || sr_swap(&g,19,20) ||
            sr_boost(&g,Hammer,17,0) || sr_boost(&g,Hammer,20,0)) return "moved a lock";
        g.phase = Phase::Fall;
        sr_step(&g);
        if (g.phase != Phase::Clear || g.hit[27] != Cage || g.kind[27] ||
            g.item[26] || g.left[KeyGoal] != pending || g.left[6] != pending ||
            !counts(g)) return "cage or key collection";
        if (g.kind[17] != (pending ? Chest : Open) || g.kind[20] != (pending ? Gate : Open) ||
            g.hit[17] != (pending ? Open : Chest) || g.hit[20] != (pending ? Open : Gate))
            return "early or missing unlock";
    }

    // On a paid turn, rotate exactly once before ticking the bomb. Its
    // last turn is playable, and a match on that turn can still save it.
    fixture(g);
    const int loop[] = {18,19,20,28,27,26};
    for (int i = 0; i < 6; ++i) g.belt[loop[i]] = 1 + loop[(i+1)%6];
    g.beltStart = 19;
    g.power[55] = Fin;
    g.power[27] = Column;
    g.item[20] = 3;
    g.left[BombGoal] = g.total[BombGoal] = 1;
    g.phase = Phase::Fall;
    g.paid = 1;
    const Game& before = remember(g);
    sr_step(&g);
    if (g.phase != Phase::Belt || g.paid != 2 || !g.duration) return "missing belt rotation";
    for (int src : loop) {
        int dst = before.belt[src]-1;
        if (g.source[dst] != src+1 || g.tiles[dst] != before.tiles[src] ||
            g.item[dst] != before.item[src] || g.power[dst] != before.power[src])
            return "belt permutation";
    }
    sr_step(&g);
    if (g.phase != Phase::Ready || g.item[28] != 2 || g.expired || !counts(g))
        return "bomb tick after belt";
    if (!sr_boost(&g,Switch,0,1)) return "free bomb turn";
    sr_step(&g);
    sr_step(&g);
    if (g.phase != Phase::Ready || g.item[28] != 2 || g.expired) return "free turn ticked bomb";
    g.phase = Phase::Fall;
    g.beltStart = 0;
    g.paid = 1;
    sr_step(&g);
    if (g.phase != Phase::Lost || g.expired != 29 || g.stars || !g.moves)
        return "bomb failed to expire";
    fixture(g, cells({26,27,36}));
    g.item[36] = 2;
    g.left[BombGoal] = g.total[BombGoal] = 1;
    if (!exchange(g,36,28) || g.item[28] || g.left[BombGoal] || !counts(g))
        return "last tick defuse";

    // Isolate existing chocolate so the only possible spread originates
    // from the generator in the opposite corner.
    fixture(g);
    block(g,0,Choc);
    block(g,1,Gap);
    block(g,8,Gap);
    g.kind[55] = Generator;
    g.tiles[55] = 0;
    g.power[16] = Fin;
    g.turn = 1;
    g.phase = Phase::Fall;
    sr_step(&g);
    if (g.phase != Phase::Grow || (g.grew != 48 && g.grew != 55) ||
        g.kind[55] != Generator || g.left[ChocGoal] != 2 || !counts(g))
        return "generator spread";

    // One Nova must hit the same area again after refill, exactly twice.
    fixture(g, cells({26,27,28}));
    g.power[27] = Nova;
    g.phase = Phase::Fall;
    for (unsigned wave = 1; wave <= 2; ++wave) {
        sr_step(&g);
        if (g.phase != Phase::Clear || g.echo[27] != wave || g.special != Nova ||
            g.chain != wave || g.award != 90*wave) return "Nova second wave";
        for (int i = 0; i < 56; ++i)
            if (g.marked[i] != bool(footprint(27,Nova) & tile(i))) return "Nova echo area";
        sr_step(&g);
        if (g.phase != Phase::Fall || !validTiles(g)) return "Nova echo refill";
    }
    sr_step(&g);
    if (g.phase != Phase::Ready || g.echo[27] || g.roundCleared != 18 ||
        g.roundChain != 2 || g.score != 270) return "extra Nova echo";
    if (auto error = adventure(g)) return error;
    return storage.intact() ? nullptr : "mechanics buffer overrun";
}

inline const char* rewards() {
    Guarded storage;
    Game& g=storage.game;
    Progress p{};
    p.day=9876;
    if (!sr_spin(&p,0) || p.coins!=10 || sr_spin(&p,1) || p.prize!=1) return "spin once";
    if (sr_buy(&p,Hammer) || !sr_buy(&p,Shuffle) || p.coins || p.inventory[2]!=1)
        return "shop debit";
    sr_open(&g,&p,1,42,0,0);
    sr_step(&g);
    if (!sr_tool(&g,&p,Shuffle,0,0) || p.inventory[2]!=1) return "free charge";
    if (sr_tool(&g,&p,Shuffle,0,0) || p.inventory[2]!=1) return "stock during deal";
    sr_step(&g);
    if (!sr_tool(&g,&p,Shuffle,0,0) || p.inventory[2]) return "extra charge";
    for (unsigned i=1; i<=5; ++i) {
        if (sr_chest(&p)) return "early chest";
        sr_open(&g,&p,i,55,1,0);
        if (!g.difficulty || (i==1 && g.moves!=14)) return "hard mode";
        g.phase=Phase::Won;
        g.stars=2;
        g.roundChain=5;
        g.roundCombos=2;
        if (!sr_record(&g,&p,0) || sr_record(&g,&p,0) || p.stars[i-1]!=2 ||
            p.unlocked!=i+1 || p.earned!=14) return "campaign settlement";
    }
    if (p.achievements!=31 || p.streak!=5 || p.won!=5 || !sr_chest(&p) ||
        sr_chest(&p) || p.coins!=90 || p.inventory[0]!=1) return "badges or chest";
    sr_open(&g,&p,6,123,2,0);
    if (!memchr(g.power,Prism,56)) return "streak gift";
    sr_open(&g,&p,1,1,2,1);
    const unsigned daily=g.level, rng=g.rng;
    g.phase=Phase::Won;
    g.stars=3;
    if (!sr_record(&g,&p,1) || p.coins!=115 || p.unlocked!=6) return "daily reward";
    sr_open(&g,&p,33,62,0,1);
    if (g.level!=daily || g.rng!=rng || g.difficulty) return "daily changed";
    g.phase=Phase::Won;
    g.stars=3;
    if (!sr_record(&g,&p,1) || p.earned || p.dailyWins!=1 ||
        p.coins!=115 || !storage.intact()) return "duplicate daily payout";
    sr_start(&g,1,42);
    if (!sr_launch(&g,&p,3) || g.loadout!=3 || !memchr(g.power,Prism,56) ||
        sr_launch(&g,&p,1) || p.coins!=100) return "starting power price";
    sr_step(&g);
    g.phase=Phase::Lost;
    g.moves=0;
    g.expired=1;
    if (sr_continue(&g,&p) || p.coins!=100) return "revived bomb loss";
    g.expired=0;
    if (!sr_continue(&g,&p) || !g.continued || g.moves!=5 ||
        p.coins!=75 || g.phase!=Phase::Ready) return "continue cost";
    g.phase=Phase::Lost;
    if (sr_continue(&g,&p) || p.coins!=75) return "continued twice";
    p.achievements=0x55;
    if (sr_outfit(&p,2)!=2 || sr_outfit(&p,3)) return "costume threshold";
    fixture(g);
    g.phase=Phase::Fall;
    g.score=g.goal;
    sr_step(&g);
    if (g.phase!=Phase::Bonus) return "skip setup";
    sr_skip(&g);
    if (g.phase!=Phase::Won || g.duration || g.score<=g.goal ||
        g.bonus!=18 || !storage.intact()) return "skipped victory";
    return nullptr;
}

inline const char* playthrough() {
    Guarded storage;
    Game& g = storage.game;
    for (unsigned level = 1; level <= Levels; ++level) {
        sr_start(&g, level, 0x91a70000u + level);
        sr_step(&g);
        if (g.moves > 80) return "invalid move budget";
        for (unsigned moves = g.moves; moves; --moves) {
            if (g.phase != Phase::Ready || g.moves != moves || !playable(g) || !counts(g))
                return "invalid ready board";
            unsigned previous = g.score;
            if (!sr_swap(&g, g.hintA, g.hintB) || g.phase != Phase::Swap) return "hint refused";
            sr_step(&g);
            if (g.phase != Phase::Clear || g.chain != 1 || g.moves != moves-1)
                return "hint produced no match";
            bool bonus = false;
            for (int step = 0; step < 256 && g.duration; ++step) {
                if (g.phase == Phase::Bonus) bonus = true;
                if (!storage.intact() || !validTiles(g) || (!bonus && g.moves != moves-1))
                    return "cascade state";
                if (g.phase == Phase::Clear) {
                    if (!g.cleared || g.cleared > 56 || g.award < 10 ||
                        g.score != previous+g.award) return "playthrough score";
                } else if (g.phase != Phase::Fall && g.phase != Phase::Mix &&
                           g.phase != Phase::Grow && g.phase != Phase::Bonus &&
                           g.phase != Phase::Belt && g.phase != Phase::Stage) {
                    return "unexpected animation";
                }
                previous = g.score;
                sr_step(&g);
            }
            if (g.duration) return "cascade step limit";
            if (g.score < previous || matched(g.tiles,g.fence) || !validTiles(g) || !counts(g))
                return "unsettled round";
            if (g.expired) {
                if (g.expired > 56 || g.item[g.expired-1] != 2 ||
                    g.phase != Phase::Lost || g.stars) return "invalid bomb loss";
                break;
            }
            if (complete(g) || !g.moves) {
                if (g.phase != (complete(g) ? Phase::Won : Phase::Lost) ||
                    (complete(g) ? !g.stars || g.stars > 3 : g.stars != 0))
                    return "playthrough result";
                break;
            }
        }
    }
    return nullptr;
}
}  // namespace EngineChecks
