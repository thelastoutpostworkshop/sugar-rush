#include "sound.h"
#include "callouts.h"
#include "cheers.h"
#include "score.h"

#include <atomic>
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
  Layer layers[16] = {};  // Two six-layer powers plus a material impact
  uint32_t noise = 0x7da350e9;
  float hiss = 0;
  int spin = -1, nextTick = 0;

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

  // A hit shares an event with the matching candies. Give the candy burst
  // a head start and leave room for the tails of a two-power combo.
  void impact(Fx fx, int delayMs, int divisor) {
    const int t = delayMs;
    switch (fx) {
      case Fx::Jelly:  // Liquid snap and two shrinking bubbles.
        add(t, 88, 380, 1270, 2950/divisor);
        add(t+28, 57, 995, 1800, 1800/divisor);
        add(t+61, 87, 630, 2410, 2090/divisor);
        break;
      case Fx::Frost:  // Brittle crack and glancing ice splinters.
        add(t, 107, 0, 0, 3850/divisor, 1);
        add(t, 75, 2470, 1070, 2320/divisor, 1);
        add(t+34, 142, 2840, 2510, 1520/divisor);
        add(t+65, 121, 1710, 1540, 1550/divisor);
        break;
      case Fx::Thick:
        add(t, 103, 1360, 340, 2700/divisor, 1);
        add(t+3, 72, 0, 0, 2840/divisor, 1);
        add(t+53, 120, 0, 0, 3520/divisor, 1);
        add(t+54, 101, 1880, 810, 1810/divisor);
        break;
      case Fx::Choc:
        add(t, 88, 565, 177, 3080/divisor);
        add(t+1, 97, 0, 0, 3050/divisor, 1);
        add(t+44, 130, 411, 129, 2260/divisor);
        break;
      case Fx::Fruit:  // Down the chute, then a little bounce.
        add(t, 151, 1570, 457, 2070/divisor, 8);
        add(t+85, 124, 480, 2190, 3190/divisor);
        add(t+132, 132, 1740, 2930, 1600/divisor);
        break;
      default: break;
    }
  }

  void trigger(Fx fx, int depth, unsigned hit = 0) {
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
      case Fx::Jelly:
      case Fx::Frost:
      case Fx::Thick:
      case Fx::Choc:
      case Fx::Fruit:
        impact(fx,0,1);
        break;
      case Fx::Bonus:  // Fast shower of sugar crystals.
        add(0, 357, 0, 0, 2200, 40);
        for (int i=0; i<7; ++i)
          add(i*43, 106, 850+i*135, 1940+i*170, 2380, 3);
        break;
      case Fx::Grow:
        add(0, 220, 324, 622, 2190, 48);
        add(72, 168, 360, 164, 1670, 24);
        add(118, 120, 0, 0, 2350, 12);
        add(156, 108, 454, 170, 1940);
        break;
      case Fx::Hammer:
        add(0, 89, 1180, 195, 3510, 1);
        add(0, 83, 0, 0, 2810, 1);
        add(6, 144, 390, 182, 2160, 4);
        add(19, 143, 2490, 2410, 1260);
        break;
      case Fx::Switch:
        add(0, 139, 720, 1760, 2260, 6);
        add(26, 135, 1630, 665, 2370, 6);
        add(63, 77, 0, 0, 1690, 8);
        break;
      case Fx::Shuffle:
        for (int i=0; i<4; ++i) {
          add(i*66, 142, 0, 0, 2700, 14);
          add(i*66+14, 147, 498+180*i, 280+282*i, 2140);
        }
        break;
      case Fx::Wheel:
        spin = nextTick = 0;
        break;
      case Fx::Reward:
        spin = -1;
        add(0, 147, 610, 2210, 2970, 8);
        add(55, 205, 0, 0, 2120, 25);
        add(72, 221, 1850, 2050, 1740);
        add(133, 242, 2570, 2880, 1480);
        break;
      case Fx::Portal:
        add(0, 191, 1700, 240, 2050, 25);
        add(17, 208, 0, 0, 1760, 41);
        add(91, 177, 420, 2100, 2290, 13);
        add(104, 146, 660, 2450, 910, 12);
        break;
      case Fx::Bomb:
        add(0, 82, 1750, 920, 2370);
        add(41, 265, 0, 0, 3550, 4);
        add(45, 389, 450, 91, 3020, 3);
        add(66, 258, 201, 111, 1380);
        break;
      case Fx::Belt:
        for (int i=0; i<3; ++i) {
          add(i*52, 59, 640-110*i, 311, 1540, 1);
          add(i*52+7, 31, 0, 0, 1690, 1);
        }
        break;
      case Fx::Boss:  // A rubbery double stomp and a descending growl.
        add(0, 224, 305, 81, 2860, 4);
        add(0, 178, 610, 152, 1650, 3);
        add(12, 231, 0, 0, 2510, 3);
        add(133, 283, 383, 123, 2420, 10);
        add(136, 252, 392, 95, 1390, 8);
        break;
      case Fx::Mystery:  // A question curls up into a tiny burst.
        add(0, 172, 1220, 530, 2030, 17);
        add(86, 188, 491, 1930, 2470, 23);
        add(166, 128, 0, 0, 2070, 6);
        add(181, 147, 2180, 1790, 1570, 3);
        break;
      case Fx::Stage:
        for (int i=0; i<3; ++i) {
          add(87*i, 126, 590+220*i, 719+325*i, 2120, 3);
          add(87*i, 74, 0, 0, 1380, 4);
        }
        add(237, 230, 1820, 2400, 1690, 12);
        break;
      case Fx::Revive:  // Heartbeat, then a bright upward sweep.
        add(0, 107, 410, 170, 2850, 5);
        add(92, 142, 503, 185, 3030, 5);
        add(151, 329, 288, 1700, 2670, 36);
        add(167, 301, 571, 3250, 1060, 41);
        add(301, 178, 2250, 2770, 1590, 4);
        break;
      case Fx::Shield:
        add(0, 134, 0, 0, 2740, 3);
        add(0, 206, 1310, 876, 2210, 2);
        add(4, 342, 1745, 1680, 1820, 6);
        add(29, 316, 2210, 2430, 1390, 5);
        break;
      case Fx::Time:  // Two dry clock ticks followed by a spring release.
        add(0, 50, 2390, 1200, 2470, 1);
        add(0, 30, 0, 0, 1350, 1);
        add(124, 55, 1770, 840, 2790, 1);
        add(124, 30, 0, 0, 1550, 1);
        add(210, 143, 550, 1370, 1870, 3);
        break;
      case Fx::Powerup:
        add(0, 173, 436, 1520, 2430, 7);
        add(43, 217, 836, 2180, 2110, 7);
        add(89, 246, 1190, 2550, 1740, 7);
        add(179, 184, 0, 0, 2050, 23);
        break;
      case Fx::Rescue:
        add(0, 173, 1540, 618, 2210, 7);
        add(80, 131, 694, 1610, 1990, 9);
        add(168, 116, 1070, 2570, 2460, 5);
        add(194, 236, 2150, 1910, 1290, 12);
        break;
    }
    if (hit >= 1 && hit <= 5) impact(Fx(unsigned(Fx::Jelly)+hit-1),84,2);
  }

  bool render(int16_t* stereo, bool stop) {
    float mono[frames] = {};
    if (stop) spin = -1;
    // Slow the ratchet over the same 2.4 seconds as the prize wheel.
    // Schedule only the next tooth so a spin never reserves the mixer.
    if (spin >= 0) {
      if (spin==nextTick && spin<465) {
        add(0, 39, 1120-spin, 430, 1880, 1);
        add(1, 16, 0, 0, 1270, 1);
        nextTick += 7 + spin*spin/4300;
      }
      if (++spin==480) spin = -1;
    }
    bool active = spin >= 0;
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

struct Speech {
  const int16_t* pcm = nullptr;
  unsigned length = 0, position = 0, pending = 0;

  template<unsigned N> void begin(const int16_t (&data)[N]) {
    pcm = data;
    length = 2*N;
    position = 0;
  }

  void request(unsigned line) {
    // Keep only the latest reward during a long cascade. Never cut a word.
    if (pcm) { pending = line; return; }
    switch (Voice(line)) {
      case Voice::Sweet: begin(Callouts::sweet); break;
      case Voice::Amazing: begin(Callouts::amazing); break;
      case Voice::SugarStorm: begin(Callouts::storm); break;
      case Voice::Encourage: begin(Callouts::encourage); break;
      case Voice::Victory: begin(Callouts::victory); break;
    }
  }

  int sample() {
    if (!pcm) return 0;
    const unsigned i = position/2;
    int value = pcm[i];
    if ((position&1) && position+1<length) value = (value+pcm[i+1])/2;
    if (++position==length) {
      pcm = nullptr;
      if (pending) { request(pending); pending = 0; }
    }
    return value;
  }
};

// All three sliders travel together in one atomic update to the I2S core.
struct Faders {
  unsigned music = 100, effects = 100, voice = 100;

  constexpr uint32_t pack() const {
    return music | (effects << 8) | (voice << 16);
  }
  static Faders unpack(uint32_t bits) {
    return {bits & 255, (bits >> 8) & 255, bits >> 16};
  }
};

struct Ramp {
  float start, step;
  Ramp(unsigned from, unsigned to)
      : start(from*.01f), step((int(to)-int(from))*(.01f/(frames-1))) {}
  float at(int i) const { return start+step*i; }
};

// The original theme peaks are about one quarter of the effect peaks.
// Keep the trim separate from the region fades, speech ducking and sliders.
constexpr float musicTrim = 4.f;

// Round off only the loudest coincident peaks. Below the knee the sum is
// unchanged. Above it the slope starts at 1 and approaches the P7 ceiling.
int mixSample(int sample) {
  constexpr int knee = 6100, headroom = 7500 - knee;
  const int over = (sample < 0 ? -sample : sample) - knee;
  if (over <= 0) return sample;
  const int level = knee + over * headroom / (over + headroom);
  return sample < 0 ? -level : level;
}

struct Playback {
  Mixer fx;
  Score::Track track;
  Speech speech;
  float fxGain = 1;
  Faders levels;

  bool render(int16_t* stereo, unsigned region, bool stop, Faders target = {}) {
    const Faders before = levels;
    levels = target;
    if (!target.music) region = 0;
    bool busy = fx.render(stereo,stop || !target.effects);
    if (!speech.pcm && !track.region && !region && fxGain==1 &&
        before.effects==100 && target.effects==100) return busy;
    const Ramp music(before.music,target.music);
    const Ramp effects(before.effects,target.effects);
    const Ramp voice(before.voice,target.voice);
    float line[frames] = {};
    const bool duck = speech.pcm && target.voice;
    track.mix(line,sine,frames,region,duck);
    float next = duck ? .46f : 1.f;
    if (next>fxGain+.04f) next=fxGain+.04f;
    if (next<fxGain-.10f) next=fxGain-.10f;
    const float delta = (next-fxGain)/frames;
    for (int i=0; i<frames; ++i) {
      float mix = line[i]*musicTrim*music.at(i)+speech.sample()*voice.at(i);
      if (stop) mix *= float(frames-1-i)/(frames-1);
      const int sample = int(mix+fxGain*effects.at(i)*stereo[2*i]);
      stereo[2*i] = stereo[2*i+1] = mixSample(sample);
      fxGain += delta;
    }
    fxGain = next;
    if (!target.music) track = {};
    if (!target.voice) speech = {};
    if (stop) {
      track = {};
      speech = {};
      fxGain = 1;
      return false;
    }
    return busy || track.region || region || speech.pcm || fxGain!=1;
  }
};

constexpr unsigned boundedVolume(unsigned percent) {
  return percent > 100 ? 100 : percent;
}

// Apply the master level after both limiters, including the effects-only path.
// Ramp over one 5 ms block. At rest the next cue starts at the selected level.
struct Master {
  int level = 100;
  void apply(int16_t* stereo, int target, bool playing) {
    if (!playing) level = target;
    if (level == 100 && target == 100) return;
    int gain = level * (frames-1);
    const int step = target - level;
    for (int i=0; i<frames; ++i) {
      const int sample = stereo[2*i] * gain / (100 * (frames-1));
      stereo[2*i] = stereo[2*i+1] = sample;
      gain += step;
    }
    level = target;
  }
};

i2s_chan_handle_t speaker = nullptr;
TaskHandle_t task = nullptr;
bool muted = false;
unsigned region = 0, percent = 100;
Faders sliders;
// Independent mailboxes let an announcement and candy hit start together.
constexpr uint32_t Settings = 1, Effect = 2, Announcement = 4, Silent = 256;
std::atomic<uint32_t> settings{100u << 16}, effect{0}, announcement{0};
std::atomic<uint32_t> mixLevels{Faders{}.pack()};

void publish() {
  settings.store(region | (muted ? Silent : 0) | (percent << 16));
  if (task) xTaskNotify(task,Settings,eSetBits);
}

void worker(void*) {
  static Playback player;
  Master master;
  Faders levels;
  int16_t samples[frames * 2];
  bool busy = false;
  unsigned musicId = 0, target = 100;
  for (;;) {
    uint32_t flags;
    bool stop = false;
    if (xTaskNotifyWait(0, UINT32_MAX, &flags, busy ? 0 : portMAX_DELAY)) {
      const unsigned state = settings.load();
      levels = Faders::unpack(mixLevels.load());
      target = state >> 16;
      stop = (state & Silent) || !target;
      musicId = stop ? 0 : state & 255;
      if (!stop && levels.effects && (flags & Effect)) {
        const uint32_t event = effect.exchange(0);
        if (event) player.fx.trigger(Fx(event & 255), int((event >> 8) & 255), event >> 16);
      }
      if (!stop && levels.voice && (flags & Announcement)) {
        const unsigned line = announcement.exchange(0);
        if (line) player.speech.request(line);
      }
    }
    const bool playing = busy;
    if (!playing) player.levels = levels;
    busy = player.render(samples,musicId,stop,levels);
    master.apply(samples,target,playing);
    size_t sent = 0;
    if (i2s_channel_write(speaker, samples, sizeof(samples), &sent, 40) != ESP_OK ||
        sent != sizeof(samples)) {
      player = {};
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
    if (xTaskCreatePinnedToCore(worker, "sugar-audio", 6144, nullptr, 2, &task, 0) == pdPASS) {
      publish();
      return true;
    }
    task = nullptr;
    i2s_channel_disable(speaker);
  }
  i2s_del_channel(speaker);
  speaker = nullptr;
  return false;
}

void mute(bool value) {
  if (muted==value) return;
  muted = value;
  publish();
}

void volume(unsigned value) {
  value = boundedVolume(value);
  if (percent == value) return;
  percent = value;
  publish();
}

void channels(unsigned music, unsigned effects, unsigned voice) {
  const Faders levels{boundedVolume(music),boundedVolume(effects),boundedVolume(voice)};
  if (levels.pack() == sliders.pack()) return;
  sliders = levels;
  mixLevels.store(levels.pack());
  if (task) xTaskNotify(task,Settings,eSetBits);
}

void music(unsigned id) {
  if (id > Score::regions) id = 0;
  if (region == id) return;
  region = id;
  publish();
}

void announce(Voice voice) {
  if (!task || muted || !percent || !sliders.voice) return;
  announcement.store(unsigned(voice));
  xTaskNotify(task,Announcement,eSetBits);
}

void play(Fx fx, int strength, unsigned hit) {
  if (!task || muted || !percent || !sliders.effects) return;
  const int limit = variations(fx);
  const unsigned depth = strength < 1 ? 1 : strength > limit ? limit : strength;
  effect.store((hit << 16) | (depth << 8) | unsigned(fx));
  xTaskNotify(task,Effect,eSetBits);
}

#if SUGAR_RUSH_TESTS
const char* checkEffects(unsigned& effects, unsigned& peak, MusicCheck* music) {
  effects = peak = 0;
  if (!task || !speaker) return "audio not initialized";

  // The game loop owns this scratch space. Never queue audio to the live worker.
  static Playback audit;
  Mixer& probe = audit.fx;
  static int16_t pcm[frames * 2];
  constexpr int lastCue = int(Fx::Rescue);
  constexpr int cueCount = lastCue + pairCount;
  constexpr unsigned voices = unsigned(Voice::Victory);
  uint32_t signatures[cueCount + 2 * (depths - 1) + 5 + Score::regions + voices];
  unsigned previews = 0, popCrossings = 0;
  auto record = [&](uint32_t signature) -> const char* {
    for (unsigned i = 0; i < previews; ++i)
      if (signatures[i] == signature) return "duplicate audio";
    signatures[previews++] = signature;
    vTaskDelay(1);
    return nullptr;
  };
  auto preview = [&](Fx fx, int strength, unsigned hit = 0) -> const char* {
    probe = {};
    probe.trigger(fx, strength, hit);
    uint32_t signature = 2166136261u;
    unsigned crossings = 0, audible = 0;
    int previous = 0;
    bool busy = true;
    const int limitMs = fx == Fx::Wheel ? 2500 : fx == Fx::Combo ? 700 : fx == Fx::Forge ? 400 :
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
    return record(signature);
  };
  for (int id = 0; id <= lastCue; ++id) {
    const Fx fx = Fx(id);
    for (int strength = 1; strength <= variations(fx); ++strength) {
      if (const char* failure = preview(fx, strength)) return failure;
      if (strength == 1 || fx == Fx::Combo) ++effects;
    }
  }
  // Two Prisms already use twelve layers. Verify every hit remains audible.
  for (unsigned h=1; h<=5; ++h)
    if (const char* failure = preview(Fx::Combo,pairCount,h)) return failure;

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

  // Check each intro and each complete spoken line without touching I2S,
  // the live player or any pending requests. Measure at full fader settings
  // so a quiet theme fails independently of the user's saved preferences.
  constexpr int introBlocks = 100;  // first half second, including fade-in
  unsigned minRms = 7500;
  for (unsigned id=1; id<=Score::regions+voices; ++id) {
    audit = {};
    const unsigned song = id<=Score::regions ? id : 0;
    if (!song) audit.speech.request(id-Score::regions);
    unsigned audible = 0;
    uint32_t signature = 2166136261u;
    uint64_t energy = 0;
    for (int block=0; block<(song ? introBlocks : 330); ++block) {
      bool active = audit.render(pcm,song,false);
      for (int i=0; i<frames; ++i) {
        const int value = pcm[2*i];
        if (value != pcm[2*i+1]) return "mix stereo mismatch";
        const unsigned level = value<0 ? -value : value;
        if (level>=7500) return "mix hit limiter";
        if (song) energy += level*level;
        if (level>peak) peak=level;
        if (level>64) ++audible;
        signature = (signature ^ uint16_t(value)) * 16777619u;
      }
      if (!active) {
        if (song) return "music stopped";
        break;
      }
      if (block%100==99) vTaskDelay(1);
    }
    if (audible<frames || audit.speech.pcm) return "music or speech duration";
    if (song) {
      const unsigned rms = unsigned(sqrtf(float(energy)/(introBlocks*frames)));
      if (rms<minRms) minRms=rms;
    }
    if (const char* failure = record(signature)) return failure;
    if (audit.render(pcm,0,true) || pcm[2*frames-1]) return "mix mute";
  }

  if (minRms<400) return "music intro too quiet";
  if (music) *music={minRms,muted ? 0u : percent,region ? sliders.music : 0u};

  // Loud overlaps must stay below the output limit without flat-topping.
  if (mixSample(6000)!=6000 || mixSample(8000)<=6100 ||
      mixSample(8000)>=mixSample(12000) || mixSample(12000)>=7500 ||
      mixSample(-12000)!=-mixSample(12000)) return "music headroom";

  // Start all three sources together. Solo each in turn, check its level,
  // then close the fader mid-playback and verify silence on both slots.
  for (unsigned channel=0; channel<3; ++channel) {
    unsigned full = 0;
    for (unsigned value=100; value>=50; value-=50) {
      const Faders solo = Faders::unpack(value << (8*channel));
      if (solo.music!=(channel==0 ? value : 0) ||
          solo.effects!=(channel==1 ? value : 0) ||
          solo.voice!=(channel==2 ? value : 0) ||
          solo.pack()!=(value << (8*channel))) return "channel settings";
      audit = {};
      audit.levels = solo;
      audit.fx.trigger(Fx::Powerup,1);
      audit.speech.request(unsigned(Voice::Victory));
      unsigned total = 0;
      for (int block=0; block<52; ++block) {
        audit.render(pcm,Score::regions,false,solo);
        for (int i=0; i<frames; ++i) {
          const int sample = pcm[2*i];
          if (sample!=pcm[2*i+1]) return "channel stereo mismatch";
          total += sample<0 ? -sample : sample;
        }
      }
      if (total<frames*64) return "silent channel";
      if (value==100) full=total;
      else if (2*total>full || full-2*total>52*frames) return "channel gain";
      audit.render(pcm,Score::regions,false,{0,0,0});
      if (pcm[2*frames-1]) return "channel ramp";
      audit.render(pcm,Score::regions,false,{0,0,0});
      for (auto sample : pcm) if (sample) return "channel did not stop";
      vTaskDelay(1);
    }
  }

  // Test the output stage on a constant signal, independent of live settings.
  Master master;
  constexpr unsigned levels[] = {100, 25, 0, 50, 101};
  for (unsigned value : levels) {
    const int target = boundedVolume(value);
    if (target != int(value == 101 ? 100 : value)) return "volume bound";
    const int start = master.level;
    for (auto& sample : pcm) sample = 5000;
    master.apply(pcm,target,true);
    for (int i=0; i<frames; ++i) {
      const int expected = 50 * (start*(frames-1-i) + target*i) / (frames-1);
      if (pcm[2*i]!=expected || pcm[2*i+1]!=expected) return "volume ramp";
    }
    for (auto& sample : pcm) sample = -5000;
    master.apply(pcm,target,true);
    for (auto sample : pcm) if (sample != -50*target) return "volume level";
  }
  for (auto& sample : pcm) sample = 5000;
  master.apply(pcm,0,false);
  for (auto sample : pcm) if (sample) return "volume zero on start";
  return nullptr;
}
#endif
}  // namespace Sound
