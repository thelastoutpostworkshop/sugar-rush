#pragma once

namespace Sound {
enum class Fx { Tap, Swap, Reject, Pop, Special, Drop, Mix, Win, Lose };

// Call from the game loop. A failed begin leaves the game playable in silence.
bool begin();
void mute(bool muted);
void play(Fx fx, int strength = 1);  // Cascade depth raises the pop pitch.
#if SUGAR_RUSH_TESTS
// Silent check for the serial test profile. A null result means success.
const char* checkEffects(unsigned& effects, unsigned& peak);
#endif
}  // namespace Sound
