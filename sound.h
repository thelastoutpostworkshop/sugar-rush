#pragma once

namespace Sound {
enum class Fx {
  Tap, Swap, Reject, Pop, Special, Drop, Mix, Win, Lose,
  Forge, Beam, Nova, Fin, Prism, Combo,
  Jelly, Frost, Thick, Choc, Fruit, Bonus, Grow, Hammer, Switch, Shuffle,
  Wheel, Reward, Portal, Bomb, Belt,
  Boss, Mystery, Stage, Revive, Shield, Time, Powerup, Rescue
};
enum class Voice { Sweet = 1, Amazing, SugarStorm, Encourage, Victory };

// Call from the game loop. A failed begin leaves the game playable in silence.
bool begin();
void mute(bool muted);
// Master level for music, voice and effects. Defaults to 100%. Mute is separate.
void volume(unsigned percent);
// Independent levels before the master. Each defaults to 100%.
void channels(unsigned music, unsigned effects, unsigned voice);
// Region 1..20 selects its loop. Zero fades out music independently.
void music(unsigned region);
void announce(Voice voice);
// Pop and Special use cascade depth. Combo uses the 1-based pair ordinal.
// A material hit (1..5) layers a second sound onto the same clear.
void play(Fx fx, int strength = 1, unsigned hit = 0);
#if SUGAR_RUSH_TESTS
// Silent check for the serial test profile. A null result means success.
struct MusicCheck {
  unsigned minIntroRms = 0, masterPercent = 0, musicPercent = 0;
};
const char* checkEffects(unsigned& effects, unsigned& peak, MusicCheck* music = nullptr);
#endif
}  // namespace Sound
