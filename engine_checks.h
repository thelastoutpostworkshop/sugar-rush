#pragma once

#include "engine.h"
#include <initializer_list>
#include <string.h>

// All fixtures use private state and
// call the same three assembly entry points as the game.
namespace EngineChecks {

inline bool validTiles(const Game& g) {
    for (uint8_t tile : g.tiles)
        if (!tile || tile > g.colors) return false;
    return true;
}

// Independent of sr_scan and sr_hint. A settled board must have no triples
// until the suggested pair is exchanged.
inline bool triple(const uint8_t* t) {
    for (int i = 0; i < 56; ++i) {
        if (i % 8 < 6 && t[i] == t[i+1] && t[i] == t[i+2]) return true;
        if (i < 40 && t[i] == t[i+8] && t[i] == t[i+16]) return true;
    }
    return false;
}

inline bool playable(const Game& g) {
    unsigned a = g.hintA, b = g.hintB;
    if (a >= 56 || b >= 56 || !validTiles(g) || triple(g.tiles)) return false;
    unsigned distance = a > b ? a-b : b-a;
    if (distance != 8 && !(distance == 1 && a/8 == b/8)) return false;
    uint8_t trial[56];
    memcpy(trial, g.tiles, sizeof trial);
    trial[a] = g.tiles[b];
    trial[b] = g.tiles[a];
    return triple(trial);
}

// Dead board with no repetitions within two cells along either axis.
// Tile 6 is reserved for injecting known runs.
inline void latin(Game& g) {
    for (int i = 0; i < 56; ++i) g.tiles[i] = 1 + (2*(i/8) + i%8) % 5;
}

inline const char* deals() {
    struct { uint32_t lo; Game game; uint32_t hi; } storage{0x52ea91fc, {}, 0xb83adc65};
    Game& g = storage.game;
    for (unsigned n = 0; n <= Levels+1; ++n) {
        unsigned level = !n ? 1 : n > Levels ? Levels : n;
        uint32_t seed = n * 1234567u;  // Includes the zero-seed fallback.
        sr_start(&g, n, seed);
        if (storage.lo != 0x52ea91fc || storage.hi != 0xb83adc65) return "deal buffer overrun";
        if (g.level != level || g.colors != (level < 5 ? 5u : 6u) ||
            g.goal != 700 + 50*level || g.moves != 18) return "level settings";
        if (g.phase != Phase::Mix || !g.duration || !g.rng || g.score) return "initial state";
        for (int i = 0; i < 56; ++i)
            if (g.marked[i] || g.drop[i] != 7) return "initial drop";
        Game repeat{};
        sr_start(&repeat, n, seed);
        if (memcmp(&repeat, &g, sizeof g)) return "unstable seed";
        sr_step(&g);
        if (g.phase != Phase::Ready || g.duration || !playable(g)) return "unplayable deal";
    }
    latin(g);
    g.phase = Phase::Fall;
    g.score = 70;
    sr_step(&g);
    if (g.phase != Phase::Mix || g.score != 70 || g.moves != 18 || !playable(g))
        return "dead board remix";
    return nullptr;
}

inline const char* swaps() {
    Game g{};
    sr_start(&g, 1, 42);
    if (sr_swap(&g, 0, 1)) return "input during mix";
    sr_step(&g);
    latin(g);
    const Game before = g;
    const unsigned invalid[][2] = {{UINT32_MAX,0}, {55,56}, {7,8}, {8,7}, {9,9}, {10,12}, {0,9}};
    for (const auto& pair : invalid) {
        if (sr_swap(&g, pair[0], pair[1]) || memcmp(&g, &before, sizeof g))
            return "invalid swap changed state";
    }
    if (!sr_swap(&g, 0, 1) || g.phase != Phase::Swap || sr_swap(&g, 2, 3))
        return "swap input lock";
    sr_step(&g);
    if (g.phase != Phase::Reject || g.tiles[0] != before.tiles[1] || g.tiles[1] != before.tiles[0])
        return "missing rejection";
    sr_step(&g);
    if (g.phase != Phase::Ready || g.moves != before.moves || g.score != before.score ||
        g.rng != before.rng || memcmp(g.tiles, before.tiles, sizeof g.tiles))
        return "swap rollback";
    return nullptr;
}

inline uint64_t cells(std::initializer_list<unsigned> indices) {
    uint64_t mask = 0;
    for (unsigned i : indices) mask |= 1ULL << i;
    return mask;
}

inline const char* matches() {
    const uint64_t cross = cells({26,27,28,19,35});
    const uint64_t five = cells({0,1,2,3,4,55});
    const uint64_t row = cells({24,25,26,27,28,29,30,31});
    const uint64_t col = cells({3,11,19,27,35,43,51});
    const uint64_t both = cells({24,25,26,27,3,11,19,35,55});
    // Fixtures specify the exact clear set and points, including overlap and
    // a late cascade where the multiplier must stay capped at five.
    struct Run { uint64_t placed, expected; unsigned prior, special, points; };
    const Run runs[] = {
        {cross, cross, 0, 0, 50},
        {cells({27,28,29,30}), row, 1, 1, 160},
        {cells({27,35,43,51}), col, 2, 1, 210},
        {five, five, 3, 2, 240},
        {both, row | both, 8, 3, 650}
    };
    for (const auto& run : runs) {
        Game g{};
        sr_start(&g, 12, 42);
        latin(g);
        for (int i = 0; i < 56; ++i)
            if (run.placed & (1ULL << i)) g.tiles[i] = 6;
        g.phase = Phase::Fall;
        g.chain = run.prior;
        g.score = 100;
        sr_step(&g);
        if (g.phase != Phase::Clear || g.special != run.special) return "wrong special";
        unsigned count = 0;
        for (int i = 0; i < 56; ++i) {
            if (g.marked[i] != ((run.expected >> i) & 1)) return "wrong clear mask";
            count += g.marked[i];
        }
        if (g.cleared != count || g.chain != run.prior+1 || g.moves != 18 ||
            g.award != run.points || g.score != 100+run.points) return "cascade scoring";
    }
    return nullptr;
}

inline const char* gravity() {
    Game g{};
    sr_start(&g, 7, 89);
    latin(g);
    g.phase = Phase::Clear;
    for (int i : {0,8,16,24,32,40,48, 1, 50, 19,35,51, 12,20,28,36,44}) g.marked[i] = 1;
    const Game before = g;
    sr_step(&g);
    if (g.phase != Phase::Fall || !g.duration || !validTiles(g) || g.rng == before.rng)
        return "refill state";
    for (int x = 0; x < 8; ++x) {
        int holes = 0;
        for (int i = x; i < 56; i += 8) holes += before.marked[i];
        int dst = x;
        for (int j = 0; j < holes; ++j, dst += 8)
            if (g.drop[dst] != holes) return "new tile distance";
        for (int src = x; src < 56; src += 8) {
            if (before.marked[src]) continue;
            if (g.tiles[dst] != before.tiles[src] || g.drop[dst] != (dst-src)/8)
                return "survivor order or distance";
            dst += 8;
        }
    }
    return nullptr;
}

inline const char* outcomes() {
    // This seed opens with 30 points, then a cascade. With no moves left,
    // the engine must finish resolving the board before choosing win or loss.
    for (Phase expected : {Phase::Won, Phase::Lost}) {
        Game g{};
        sr_start(&g, 12, 0x12345678);
        sr_step(&g);
        g.moves = 1;
        g.goal = expected == Phase::Won ? 40 : 999999;
        if (!sr_swap(&g, g.hintA, g.hintB)) return "last move refused";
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
    for (unsigned level = 1; level <= Levels; ++level) {
        Game g{};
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
                if (!validTiles(g) || g.moves != moves-1) return "cascade state";
                if (g.phase == Phase::Clear) {
                    if (g.cleared < 3 || g.cleared > 56 || g.award < 30 ||
                        g.score != previous+g.award) return "playthrough score";
                    previous = g.score;
                } else if (g.phase != Phase::Fall && g.phase != Phase::Mix) {
                    return "unexpected animation";
                }
                sr_step(&g);
            }
            if (g.duration) return "cascade step limit";
            if (g.moves != moves-1 || g.score != previous || triple(g.tiles) || !validTiles(g))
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
