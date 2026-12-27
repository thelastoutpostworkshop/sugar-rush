#pragma once
#include <stddef.h>
#include <stdint.h>

// Memory shared with engine.S. Each row is eight bytes. Colors are 1..6, with 0 reserved for Prisms.
enum class Phase : uint32_t { Ready, Swap, Reject, Clear, Fall, Mix, Won, Lost };

struct Game {
    uint8_t tiles[56], marked[56], drop[56];
    uint32_t rng, score, moves, goal, chain, level;
    uint32_t hintA, hintB, award, cleared, special;
    Phase phase;
    uint32_t from, to, duration, colors;
    // 0 plain, 1 row Beam, 2 column Beam, 3 Nova, 4 Fin, 5 Prism.
    // born/fired describe the Clear animation. New powers settle in Fall.
    uint8_t power[56], born[56], fired[56], target[56]; // target holds source + 1
    uint32_t combo; // sorted pair, Beam normalized to 1, e.g. 13 = Beam + Nova
    uint8_t shape[56], queue[56]; // assembly scratch for connected matches
};
static_assert(offsetof(Game, rng) == 168 && offsetof(Game, phase) == 212 &&
              offsetof(Game, colors) == 228 && offsetof(Game, power) == 232 &&
              offsetof(Game, combo) == 456 && sizeof(Game) == 572);

constexpr unsigned Levels = 12;

extern "C" {
    void sr_start(Game* game, unsigned level, uint32_t seed);
    // Adjacent cells in a settled board. A match spends a move after animation.
    int sr_swap(Game* game, unsigned from, unsigned to);
    // Advance one completed animation. Ready / Won / Lost are stable.
    void sr_step(Game* game);
}
