#pragma once
#include <stddef.h>
#include <stdint.h>

// Memory shared with engine.S. Each row is eight bytes. Tile IDs are 1..6.
enum class Phase : uint32_t { Ready, Swap, Reject, Clear, Fall, Mix, Won, Lost };

struct Game {
    uint8_t tiles[56], marked[56], drop[56];
    uint32_t rng, score, moves, goal, chain, level;
    uint32_t hintA, hintB, award, cleared, special;
    Phase phase;
    uint32_t from, to, duration, colors;
};
static_assert(offsetof(Game, rng) == 168 && offsetof(Game, phase) == 212 &&
              offsetof(Game, colors) == 228 && sizeof(Game) == 232);

constexpr unsigned Levels = 12;

extern "C" {
    void sr_start(Game* game, unsigned level, uint32_t seed);
    // Adjacent cells in a settled board. A match spends a move after animation.
    int sr_swap(Game* game, unsigned from, unsigned to);
    // Advance one completed animation. Ready / Won / Lost are stable.
    void sr_step(Game* game);
}
