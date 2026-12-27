#include "sound.h"

#include <stdint.h>
#include <math.h>
#include <driver/i2s_std.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace Sound {
namespace {
constexpr int rate = 48000;
constexpr int frames = rate / 200;  // 5 ms between checks for new effects
constexpr int perMs = rate / 1000;
float sine[256];

// The engine orders pairs by the first power, then the second. Stagger the
// two gestures so the second one cuts through the tail of the first.
struct Pair { Fx first, second; int delayMs; };
constexpr Pair pairs[] = {
  {Fx::Beam, Fx::Beam,   88}, {Fx::Beam, Fx::Nova, 145},
  {Fx::Beam, Fx::Fin,   114}, {Fx::Beam, Fx::Prism, 165},
  {Fx::Nova, Fx::Nova,  214}, {Fx::Nova, Fx::Fin,  152},
  {Fx::Nova, Fx::Prism, 190}, {Fx::Fin,  Fx::Fin,  128},
  {Fx::Fin,  Fx::Prism, 205}, {Fx::Prism, Fx::Prism, 232}
};
constexpr int pairCount = sizeof(pairs) / sizeof(pairs[0]);
constexpr int depths = 8;
constexpr int variations(Fx fx) {
  if (fx == Fx::Combo) return pairCount;
  return fx == Fx::Pop || fx == Fx::Special ? depths : 1;
}

// Each layer is a continuous pitch sweep or a burst of filtered noise.
// Negative age schedules a delayed sparkle without blocking the game.
struct Layer {
  int age, length, attack, peak;
  uint32_t phase, step;
  int32_t slope;
  float decay;
};

struct Mixer {
  Layer layers[12] = {};
  uint32_t noise = 0x7da350e9;
  float hiss = 0;

  void add(int delayMs, int durationMs, int fromHz, int toHz, int peak, int attackMs = 2) {
    Layer* v = layers;
    for (auto& candidate : layers) {
      if (!candidate.length) { v = &candidate; break; }
      // On a burst of input, replace the layer closest to finishing.
      if (candidate.length - candidate.age < v->length - v->age) v = &candidate;
    }
    const int length = durationMs * perMs;
    constexpr float hz = 4294967296.f / rate;
    *v = {-delayMs * perMs, length, attackMs * perMs, peak, 0,
          uint32_t(fromHz * hz), int32_t((toHz - fromHz) * hz / length), 1.f / length};
  }

  // A pair can use up to six layers per power. The follow-up has a different
  // contour even when two identical pieces fire in succession.
  void power(Fx fx, int t, bool follow) {
    switch (fx) {
      case Fx::Beam:  // Bright zap with a thin reflection behind it.
        add(t, 187, follow ? 530 : 1910, follow ? 2840 : 260, 2850, 4);
        add(t + 3, 119, follow ? 795 : 2650, follow ? 3190 : 490, 1100);
        add(t, 68, 0, 0, 2000, 3);
        add(t + 77, 163, follow ? 1180 : 1540, 350, 1260, 6);
        break;
      case Fx::Nova:  // Hard shell crack, round impact and a longer noise tail.
        add(t, 91, 990, 176, 1890, 1);
        add(t + 9, 330, follow ? 395 : 472, 91, 2880, 7);
        add(t + 2, 246, 0, 0, 2660, 4);
        add(t + 71, 288, follow ? 286 : 335, 93, 1510, 13);
        add(t + 91, 318, 0, 0, 1480, 23);
        break;
      case Fx::Fin: {  // A diving whistle and the bubbles it leaves behind.
        const int f = follow ? 915 : 710;
        add(t, 136, f, 2530, 2650, 12);
        add(t + 5, 150, 0, 0, 1780, 22);
        add(t + 84, 89, 2050, f, 1940, 5);
        add(t + 147, 77, f - 250, f * 2, 3180);
        add(t + 192, 91, f + 155, f * 3, 1850);
        break;
      }
      case Fx::Prism:  // A glassy sweep fans out into glints.
        add(t, 333, follow ? 2310 : 480, follow ? 355 : 2490, 2780, 32);
        add(t + 21, 294, follow ? 2020 : 750, follow ? 290 : 2830, 1470, 44);
        add(t, 371, 0, 0, 2250, 28);
        add(t + 91, 165, 2490, 2090, 1240);
        add(t + 160, 185, 1740, 2080, 1320);
        add(t + 228, 215, 2740, 3030, 1100);
        break;
      default: break;
    }
  }

  void trigger(Fx fx, int depth) {
    const int pitch = 390 + 80 * depth;
    switch (fx) {
      case Fx::Tap:
        add(0, 44, 915, 1390, 2150);
        add(0, 17, 2020, 1880, 650, 1);
        break;
      case Fx::Swap:
        add(0, 94, 450, 1310, 2050, 10);
        add(9, 74, 0, 0, 1550, 15);
        break;
      case Fx::Reject:
        add(0, 160, 436, 210, 2400);
        add(0, 123, 463, 195, 1000);
        break;
      case Fx::Pop:
      case Fx::Special:
        add(0, 73, pitch, pitch * 3, 3750);
        add(1, 24, 0, 0, 1900, 1);
        add(25, 96, pitch * 2, pitch * 3, 1230);
        if (fx == Fx::Special) {
          add(12, 145, 0, 0, 2900, 12);
          add(57, 166, 1650, 2700, 1580);
          add(103, 165, 2720, 2990, 1070);
        }
        break;
      case Fx::Drop:
        add(0, 46, 660, 310, 1680, 1);
        add(22, 35, 800, 590, 1010, 1);
        break;
      case Fx::Mix:
        add(0, 285, 0, 0, 3800, 69);
        add(0, 145, 1350, 365, 1900, 22);
        add(96, 200, 370, 1780, 2250, 33);
        break;
      case Fx::Win:
        add(0, 285, 455, 2080, 3250, 18);
        add(4, 330, 0, 0, 2300, 40);
        for (int i = 0; i < 6; ++i)
          add(97 + i * 43, 220, 1310 + i * 233, 1440 + i * 245, 1560);
        break;
      case Fx::Lose:
        add(0, 450, 710, 142, 3060, 15);
        add(12, 440, 715, 113, 1570, 15);
        add(160, 245, 0, 0, 1550, 25);
        break;
      case Fx::Forge:  // A sugar shell snaps into place and shimmers.
        add(0, 69, 790, 340, 2950, 1);
        add(0, 28, 0, 0, 2190, 1);
        add(24, 156, 520, 2150, 2350, 8);
        add(71, 257, 1620, 1810, 1630);
        add(76, 194, 2530, 2400, 1180);
        break;
      case Fx::Beam:
      case Fx::Nova:
      case Fx::Fin:
      case Fx::Prism:
        power(fx, 0, false);
        break;
      case Fx::Combo: {
        if (depth < 1 || depth > pairCount) break;
        const Pair& pair = pairs[depth - 1];
        power(pair.first, 0, false);
        power(pair.second, pair.delayMs, true);
        break;
      }
    }
  }

  bool render(int16_t* stereo, bool stop) {
    float mono[frames] = {};
    bool active = false;
    for (auto& v : layers) {
      if (!v.length) continue;
      const float rise = 1.f / v.attack;
      for (int i = 0; i < frames && v.age < v.length; ++i, ++v.age) {
        if (v.age < 0) continue;
        float sample;
        if (v.step) {
          sample = sine[v.phase >> 24];
          v.phase += v.step;
          v.step += v.slope;
        } else {
          noise = noise * 1664525u + 1013904223u;
          hiss += 0.4f * ((int(noise >> 16) - 32768) / 32768.f - hiss);
          sample = hiss;
        }
        const float tail = 1.f - v.age * v.decay;
        const float attack = v.age < v.attack ? v.age * rise : 1.f;
        mono[i] += v.peak * attack * tail * tail * sample;
      }
      if (stop || v.age >= v.length) v.length = 0;
      else active = true;
    }
    for (int i = 0; i < frames; ++i) {
      float value = mono[i];
      if (stop) value *= float(frames - 1 - i) / (frames - 1);
      // P7 amplifier uses one slot. Duplicate mono and limit overlapping pops.
      const int sample = int(value);
      stereo[2*i] = stereo[2*i+1] = sample < -7500 ? -7500 : sample > 7500 ? 7500 : sample;
    }
    return active;
  }
};

i2s_chan_handle_t speaker = nullptr;
TaskHandle_t task = nullptr;
bool muted = false;

void worker(void*) {
  Mixer mixer;
  int16_t samples[frames * 2];
  bool busy = false;
  for (;;) {
    // A single-slot mailbox favors prompt feedback over replaying stale taps.
    uint32_t event;
    bool stop = false;
    if (xTaskNotifyWait(0, UINT32_MAX, &event, busy ? 0 : portMAX_DELAY)) {
      if (!event) stop = true;
      else mixer.trigger(Fx(event & 255), int(event >> 8));
    }
    busy = mixer.render(samples, stop);
    size_t sent = 0;
    if (i2s_channel_write(speaker, samples, sizeof(samples), &sent, 40) != ESP_OK ||
        sent != sizeof(samples)) {
      mixer = {};
      busy = false;
    }
  }
}
}  // namespace

bool begin() {
  if (task) return true;
  for (int i = 0; i < 256; ++i) sine[i] = sinf(i * (6.28318531f / 256));
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  channel.dma_desc_num = 4;
  channel.dma_frame_num = frames;
  channel.auto_clear_after_cb = true;  // silence while the worker sleeps
  if (i2s_new_channel(&channel, &speaker, nullptr) != ESP_OK) return false;
  const i2s_std_config_t config = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
    .gpio_cfg = {.mclk = I2S_GPIO_UNUSED, .bclk = GPIO_NUM_42, .ws = GPIO_NUM_2,
                 .dout = GPIO_NUM_41, .din = I2S_GPIO_UNUSED, .invert_flags = {}}
  };
  if (i2s_channel_init_std_mode(speaker, &config) == ESP_OK && i2s_channel_enable(speaker) == ESP_OK) {
    if (xTaskCreatePinnedToCore(worker, "sugar-sfx", 5120, nullptr, 2, &task, 0) == pdPASS)
      return true;
    task = nullptr;
    i2s_channel_disable(speaker);
  }
  i2s_del_channel(speaker);
  speaker = nullptr;
  return false;
}

void mute(bool value) {
  muted = value;
  if (muted && task) xTaskNotify(task, 0, eSetValueWithOverwrite);
}

void play(Fx fx, int strength) {
  if (!task || muted) return;
  const int limit = variations(fx);
  const unsigned depth = strength < 1 ? 1 : strength > limit ? limit : strength;
  xTaskNotify(task, (depth << 8) | unsigned(fx), eSetValueWithOverwrite);
}

#if SUGAR_RUSH_TESTS
const char* checkEffects(unsigned& effects, unsigned& peak) {
  effects = peak = 0;
  if (!task || !speaker) return "audio not initialized";

  // The game loop owns this scratch space. Never queue audio to the live worker.
  static Mixer probe;
  static int16_t pcm[frames * 2];
  constexpr int cueCount = int(Fx::Combo) + pairCount;
  uint32_t signatures[cueCount + 2 * (depths - 1)];
  unsigned previews = 0, popCrossings = 0;
  auto preview = [&](Fx fx, int strength) -> const char* {
    probe = {};
    probe.trigger(fx, strength);
    uint32_t signature = 2166136261u;
    unsigned crossings = 0, audible = 0;
    int previous = 0;
    bool busy = true;
    const int limitMs = fx == Fx::Combo ? 700 : fx == Fx::Forge ? 400 :
                        fx >= Fx::Beam ? 520 : 1000;
    for (int block = 0; busy; ++block) {
      if ((block + 1) * frames >= limitMs * perMs) return "effect timed out";
      busy = probe.render(pcm, false);
      for (int i = 0; i < frames; ++i) {
        const int sample = pcm[2*i];
        if (sample != pcm[2*i+1]) return "stereo mismatch";
        signature = (signature ^ uint16_t(sample)) * 16777619u;
        const unsigned level = sample < 0 ? -sample : sample;
        if (level >= 7500) return "effect hit limiter";
        if (level > peak) peak = level;
        if (level > 64) ++audible;
        // Count rising zero crossings after the initial noise burst (25-60 ms).
        if (block >= 5 && block < 12 && previous <= 0 && sample > 0) ++crossings;
        previous = sample;
      }
    }
    if (audible < frames || previous != 0) return "bad effect envelope";
    if (fx == Fx::Pop) {
      if (strength == 1) popCrossings = crossings;
      if (strength == depths && (!popCrossings || crossings <= popCrossings))
        return "pop pitch did not rise";
    }
    for (unsigned i = 0; i < previews; ++i)
      if (signatures[i] == signature) return "duplicate effect";
    signatures[previews++] = signature;
    return nullptr;
  };
  for (int id = 0; id <= int(Fx::Combo); ++id) {
    const Fx fx = Fx(id);
    for (int strength = 1; strength <= variations(fx); ++strength) {
      if (const char* failure = preview(fx, strength)) return failure;
      if (strength == 1 || fx == Fx::Combo) ++effects;
    }
  }

  probe.trigger(Fx::Tap, 1);
  if (!probe.render(pcm, false) || probe.render(pcm, true)) return "mute failed";
  unsigned head = 0, tail = 0;
  for (int i = 0; i < frames; ++i) {
    const int sample = pcm[2*i];
    if (i < frames / 4) head += sample < 0 ? -sample : sample;
    if (i >= frames * 3 / 4) tail += sample < 0 ? -sample : sample;
  }
  if (head <= tail || pcm[2*frames-1]) return "missing mute fade";
  if (probe.render(pcm, false)) return "mute did not stop";
  for (auto sample : pcm) if (sample) return "mute not silent";
  return nullptr;
}
#endif
}  // namespace Sound
