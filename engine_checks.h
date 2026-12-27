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

inline Mask cells(std::initializer_list<unsigned> indices) {
    Mask mask = 0;
    for (unsigned i : indices) mask |= tile(i);
    return mask;
}

inline bool validTiles(const Game& g) {
    for (int i = 0; i < 56; ++i) {
        if (g.power[i] > Prism || g.tiles[i] > g.colors) return false;
        if ((g.tiles[i] == 0) != (g.power[i] == Prism)) return false;
    }
    return true;
}

// Independent of assembly hint search. Prisms have no matching color.
inline bool matched(const uint8_t* t) {
    for (int i = 0; i < 56; ++i) {
        if (!t[i]) continue;
        if (i % 8 < 6 && t[i] == t[i+1] && t[i] == t[i+2]) return true;
        if (i < 40 && t[i] == t[i+8] && t[i] == t[i+16]) return true;
        if (i < 48 && i % 8 < 7 && t[i] == t[i+1] &&
            t[i] == t[i+8] && t[i] == t[i+9]) return true;
    }
    return false;
}

inline bool playable(const Game& g) {
    unsigned a = g.hintA, b = g.hintB;
    if (a >= 56 || b >= 56 || !validTiles(g) || matched(g.tiles)) return false;
    unsigned distance = a > b ? a-b : b-a;
    if (distance != 8 && !(distance == 1 && a/8 == b/8)) return false;
    if (g.power[a] >= Fin || g.power[b] >= Fin || (g.power[a] && g.power[b])) return true;
    uint8_t trial[56];
    memcpy(trial, g.tiles, sizeof trial);
    trial[a] = g.tiles[b];
    trial[b] = g.tiles[a];
    return matched(trial);
}

// A dead board. The sixth color is reserved for isolated test patterns.
inline void fixture(Game& g, Mask pattern = 0) {
    memset(&g, 0, sizeof g);
    g.rng = 0x12345678;
    g.level = 12;
    g.moves = 18;
    g.colors = 6;
    g.goal = 1300;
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

inline const char* deals() {
    Guarded storage;
    Game& g = storage.game;
    for (unsigned n = 0; n <= Levels+1; ++n) {
        unsigned level = !n ? 1 : n > Levels ? Levels : n;
        uint32_t seed = n * 1234567u;
        sr_start(&g, n, seed);
        if (!storage.intact()) return "deal buffer overrun";
        if (g.level != level || g.colors != (level < 5 ? 5u : 6u) ||
            g.goal != 700 + 50*level || g.moves != 18) return "level settings";
        if (g.phase != Phase::Mix || !g.duration || !g.rng || g.score || g.combo) return "initial state";
        for (int i = 0; i < 56; ++i)
            if (g.marked[i] || g.drop[i] != 7 || g.power[i] || g.born[i] ||
                g.fired[i] || g.target[i]) return "dirty deal";
        Game repeat{};
        sr_start(&repeat, n, seed);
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
    const Game before = g;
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
    const Game before = g;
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
        const Game ended = g;
        if (sr_swap(&g, 0, 1)) return "input after result";
        sr_step(&g);
        if (memcmp(&g, &ended, sizeof g)) return "unstable result";
    }
    return nullptr;
}

inline const char* playthrough() {
    Guarded storage;
    Game& g = storage.game;
    for (unsigned level = 1; level <= Levels; ++level) {
        sr_start(&g, level, 0x91a70000u + level);
        sr_step(&g);
        // Bound both the round and each cascade independently.
        for (unsigned moves = 18; moves; --moves) {
            if (g.phase != Phase::Ready || g.moves != moves || !playable(g))
                return "invalid ready board";
            unsigned previous = g.score;
            if (!sr_swap(&g, g.hintA, g.hintB) || g.phase != Phase::Swap) return "hint refused";
            sr_step(&g);
            if (g.phase != Phase::Clear || g.chain != 1) return "hint produced no match";
            for (int step = 0; step < 128 && g.duration; ++step) {
                if (!storage.intact() || !validTiles(g) || g.moves != moves-1) return "cascade state";
                if (g.phase == Phase::Clear) {
                    if (!g.cleared || g.cleared > 56 || g.award < 10 ||
                        g.score != previous+g.award) return "playthrough score";
                    previous = g.score;
                } else if (g.phase != Phase::Fall && g.phase != Phase::Mix) {
                    return "unexpected animation";
                }
                sr_step(&g);
            }
            if (g.duration) return "cascade step limit";
            if (g.moves != moves-1 || g.score != previous || matched(g.tiles) || !validTiles(g))
                return "unsettled round";
            if (g.score >= g.goal || !g.moves) {
                if (g.phase != (g.score >= g.goal ? Phase::Won : Phase::Lost))
                    return "playthrough result";
                break;
            }
        }
    }
    return nullptr;
}
}  // namespace EngineChecks
