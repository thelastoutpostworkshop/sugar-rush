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
  const unsigned depth = strength < 1 ? 1 : strength > 8 ? 8 : strength;
  xTaskNotify(task, (depth << 8) | unsigned(fx), eSetValueWithOverwrite);
}

#if SUGAR_RUSH_TESTS
const char* checkEffects(unsigned& effects, unsigned& peak) {
  effects = peak = 0;
  if (!task || !speaker) return "audio not initialized";

  // The game loop owns this scratch space. Never queue audio to the live worker.
  static Mixer probe;
  static int16_t pcm[frames * 2];
  unsigned popCrossings = 0;
  constexpr int count = int(Fx::Lose) + 1;
  for (int id = 0; id <= count; ++id) {
    // One extra run measures the pitch of a long cascade against a normal pop.
    const bool cascade = id == count;
    const Fx fx = cascade ? Fx::Pop : Fx(id);
    probe = {};
    probe.trigger(fx, cascade ? 8 : 1);
    unsigned crossings = 0, audible = 0;
    int previous = 0;
    bool busy = true;
    for (int block = 0; busy && block < rate / frames; ++block) {
      busy = probe.render(pcm, false);
      for (int i = 0; i < frames; ++i) {
        const int sample = pcm[2*i];
        if (sample != pcm[2*i+1]) return "stereo mismatch";
        const unsigned level = sample < 0 ? -sample : sample;
        if (level >= 7500) return "effect hit limiter";
        if (level > peak) peak = level;
        if (level > 64) ++audible;
        // Count rising zero crossings after the initial noise burst (25-60 ms).
        if (block >= 5 && block < 12 && previous <= 0 && sample > 0) ++crossings;
        previous = sample;
      }
    }
    if (busy) return "effect timed out";
    if (audible < frames || previous != 0) return "bad effect envelope";
    if (cascade) {
      if (!popCrossings || crossings <= popCrossings) return "pop pitch did not rise";
    } else {
      if (fx == Fx::Pop) popCrossings = crossings;
      ++effects;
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
