#pragma once
#include <stddef.h>
#include <stdint.h>

// Memory shared with engine.S. Each row is eight bytes. Colors are 1..6, 0 for Prisms or terrain.
enum class Phase : uint32_t { Ready, Swap, Reject, Clear, Fall, Mix, Won, Lost, Bonus, Grow };

enum Terrain : uint8_t { Open, Gap, Frost, Thick, Choc, Fruit };
enum Objective : uint8_t { JellyGoal, FrostGoal=7, FruitGoal, ChocGoal };
enum Booster : uint32_t { Hammer=1, Switch=2, Shuffle=3 };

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
    // Fixed terrain. Fruit falls through open cells, jelly stays on the board.
    uint8_t kind[56], jelly[56], hit[56]; // hit = old terrain on impact, 1 for jelly
    // Indices: jelly layers, colors 1..6, frosting layers, fruit, chocolate.
    uint32_t left[10], total[10];
    uint32_t stars, star2, star3; // awarded stars and score thresholds
    uint32_t boosters, action; // available bits 1/2/4, current booster ID or 0
    uint32_t bonus, grew, turn; // extra moves banked, new Choc index+1, internal flags
};
static_assert(offsetof(Game, rng) == 168 && offsetof(Game, phase) == 212 &&
              offsetof(Game, colors) == 228 && offsetof(Game, power) == 232 &&
              offsetof(Game, combo) == 456 && offsetof(Game, kind) == 572 && offsetof(Game, left) == 740 &&
              offsetof(Game, stars) == 820 && sizeof(Game) == 852);

constexpr unsigned Levels = 30;

extern "C" {
    void sr_start(Game* game, unsigned level, uint32_t seed);
    // Adjacent cells in a settled board. A match spends a move after animation.
    int sr_swap(Game* game, unsigned from, unsigned to);
    // Hammer one cell, switch two neighbors or reshuffle. Each is free once per round.
    int sr_boost(Game* game, unsigned id, unsigned a, unsigned b);
    // Advance one completed animation. Ready / Won / Lost are stable.
    void sr_step(Game* game);
}
