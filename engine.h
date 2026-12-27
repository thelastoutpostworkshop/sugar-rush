#pragma once
#include <stddef.h>
#include <stdint.h>

// Memory shared with engine.S. Each row is eight bytes. Colors are 1..6, 0 for Prisms or terrain.
enum class Phase : uint32_t { Ready, Swap, Reject, Clear, Fall, Mix, Won, Lost, Bonus, Grow, Belt, Stage };

enum Terrain : uint8_t { Open, Gap, Frost, Thick, Choc, Fruit, Cage, Chest, Gate, Generator };
enum Objective : uint8_t { JellyGoal, FrostGoal=7, FruitGoal, ChocGoal, CageGoal, KeyGoal, BombGoal };
enum Booster : uint32_t { Hammer=1, Switch=2, Shuffle=3 };

enum Quest : uint32_t { NoQuest, MakeBeam, MakeNova, MakePrism, MakeCombo, Glaze, Rescue };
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
    uint32_t left[13], total[13]; // + cages, keys, bombs
    uint32_t stars, star2, star3; // awarded stars and score thresholds
    uint32_t boosters, action; // available bits 1/2/4, current booster ID or 0
    uint32_t bonus, grew, turn; // extra moves banked, new Choc index+1, internal flags
    uint32_t gateColor, beltStart, portalIn, portalOut; // indices are 1-based
    uint32_t paid, expired, stages, difficulty; // bomb index+1, last effect step
    uint32_t roundCombos, roundCleared, roundChain, recorded;
    uint8_t item[56]; // travels with candy: 1 key, 2..11 bomb with value-1 turns
    uint8_t fence[56]; // bit 0 right, bit 1 below
    uint8_t belt[56]; // destination index+1 or zero
    uint8_t source[56]; // previous index+1 for falling or moving tiles, 0 refill
    uint8_t delay[56]; // zero-based firing order for Clear
    uint8_t echo[56]; // 1 pending second Nova blast, 2 second impact
    // Version 4. Fields below leave offsets of the original engine intact.
    uint32_t quest, remaining, required, pairGoal; // Quest plus combo code
    uint32_t gravity, stage, bossHP, bossMax; // 0 down, 1 up, 2 left, 3 right. Stage 0 single, 1 or 2
    uint32_t turns, attack, revealed, freed; // last three store cell+1, zero if none
    uint32_t continued, loadout, cycle, reserve, flags;
    uint8_t armor[56], honey[56], glaze[56], rescue[56], feeder[56], portals[56];
    // Armor is 3..5 above Thick. Honey marks cages. Glaze 1=painted, 2=unpainted.
    // Feeder 1 special, 2 bomb, 3 blocker. Portals store the paired exit+1 at each inlet.
    // item 12 color-changing, 13 mystery. Rescue marks hidden creatures.
};
static_assert(offsetof(Game, rng) == 168 && offsetof(Game, phase) == 212 &&
              offsetof(Game, colors) == 228 && offsetof(Game, power) == 232 &&
              offsetof(Game, combo) == 456 && offsetof(Game, kind) == 572 && offsetof(Game, left) == 740 &&
              offsetof(Game, stars) == 844 && offsetof(Game, item) == 924 && offsetof(Game, quest) == 1260 && offsetof(Game, armor)==1328 && sizeof(Game) == 1664);

constexpr unsigned Levels = 200;

struct Progress {
    uint8_t stars[Levels]{};
    uint32_t unlocked=1, best=0, coins=0, inventory[3]{};
    uint32_t streak=0, peakStreak=0, played=0, won=0, combos=0, cleared=0, bestChain=0;
    uint32_t hardWins=0, dailyWins=0, achievements=0, chests=0;
    uint32_t day=0, lastSpin=0, lastDaily=0, prize=0, earned=0;
};
static_assert(offsetof(Progress, unlocked) == 200 && sizeof(Progress)==288);

extern "C" {
    void sr_start(Game* game, unsigned level, uint32_t seed);
    void sr_open(Game* game, Progress* save, unsigned level, unsigned seed, unsigned difficulty, unsigned daily);
    void sr_skip(Game* game);
    unsigned sr_outfit(Progress* save, unsigned choice);
    int sr_launch(Game* game, Progress* save, unsigned choice);
    int sr_continue(Game* game, Progress* save);
    int sr_record(Game* game, Progress* save, unsigned daily);
    int sr_buy(Progress* save, unsigned tool);
    int sr_spin(Progress* save, unsigned seed);
    int sr_chest(Progress* save);
    int sr_tool(Game* game, Progress* save, unsigned id, unsigned a, unsigned b);
    // Adjacent cells in a settled board. A match spends a move after animation.
    int sr_swap(Game* game, unsigned from, unsigned to);
    // Hammer one cell, switch two neighbors or reshuffle. Each is free once per round.
    int sr_boost(Game* game, unsigned id, unsigned a, unsigned b);
    // Advance one completed animation. Ready / Won / Lost are stable.
    void sr_step(Game* game);
}
