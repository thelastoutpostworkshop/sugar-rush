#pragma once

#include <stdint.h>

// Original Sugar Rush music. The time unit is one 5 ms stereo DMA block.
// Each row of the score holds eight bars, with one character per eighth.
// Digits are scale degrees (8 and 9 continue the scale). A dot is a rest.
namespace Score {
enum Mode { Major, Dorian, Lydian, Minor, Mixolydian };
constexpr int intervals[][7] = {
  {0,2,4,5,7,9,11}, {0,2,3,5,7,9,10}, {0,2,4,6,7,9,11},
  {0,2,3,5,7,8,10}, {0,2,4,5,7,9,10}
};

struct Theme {
  uint8_t eighth, swing, key; // key in semitones above A2
  Mode mode;
  uint8_t bass, replies, brush; // rhythm masks, low bit first
  float second, third;         // lead timbre
  char roots[9], tune[65];
};

constexpr Theme themes[] = {
  // Berry Hills: a bright mallet skips between offbeat replies.
  {54,4,8,Major, 0x29,0x44,0xaa, .24f,.05f, "16425341",
    "3.56..2." "1..35.3." "4.6..865" ".2.4..1."
    "5.27..9." "8..53.2." "4.3.6..2" ".53..1.."},
  // Cocoa Cove: swung reed and a warm bass.
  {66,9,3,Mixolydian, 0x51,0x84,0x22, .05f,.22f, "41741421",
    "..6.4.3." "5..31.2." "4.2..7.." ".68..6.4"
    "3..5...8" "6..42.4." "2.1..42." "3...1..."},
  // Mint Moon: wide gaps, smooth attacks and high glass droplets.
  {79,0,5,Lydian, 0x11,0x4a,0x20, .07f,.02f, "12531652",
    "8...4.5." "..92..6." "7...52.." ".3..7..."
    "5..84.3." "6..3..1." "..5.7..9" "8...2..."},
  // Caramel Canyon: a dry, low pluck with a galloping pattern.
  {58,5,1,Dorian, 0x49,0x92,0x44, .29f,.17f, "14175471",
    "13..5.4." ".6..4..6" "5.31..2." "7...52.4"
    "..2.55.7" "6..1.6.." "4.2.7..5" "3.21...."},
  // Bubblegum Bay: playful high notes behind the beat.
  {50,1,6,Major, 0x25,0x88,0xea, .33f,.02f, "46251541",
    ".4.86..5" "3..1.63." ".2.46.2." "5.79..5."
    ".8.53..2" "7..2.57." ".6.4.386" "5..8...."},
  // Cookie Factory: clockwork clicks over short, answering phrases.
  {47,0,3,Mixolydian, 0x55,0xaa,0xba, .13f,.29f, "17142451",
    "3.3..251" "..4.27.." "55..32.3" "6..6..4."
    "2.2..164" "..6.48.." "55..72.4" "3..1..5."},
  // Toffee Tower: a rising music-box figure with space to ring.
  {62,3,9,Lydian, 0x21,0x4c,0x88, .18f,.09f, "35126251",
    "3..57..8" ".7.25..." "1..35..9" "4.2..6.."
    "6.3.1..5" ".6.49..." "7..25..3" "8...5..."},
  // Licorice Lagoon: a dark, floating pulse.
  {75,7,0,Minor, 0x49,0xa0,0x48, .04f,.14f, "16741251",
    ".5..3..2" "1.6..3.." ".4..72.." "4..1..6."
    ".3..85.." "2.4..6.." ".5..32.7" "1...3..."},
  // Chocolate Volcano: low repeating accents that open out on bar five.
  {49,2,4,Dorian, 0x95,0x42,0xfa, .31f,.12f, "15471341",
    "1.13..5." "2.25..4." ".61.4..3" "22..7.5."
    "8.85..3." "7..5.37." ".68.4..2" "31..5..."},
  // Sugar Kingdom: rounded fanfare and a relaxed answering phrase.
  {56,5,5,Major, 0x31,0x8a,0xaa, .18f,.16f, "15364251",
    "5..382.." ".75..92." "33..5.7." ".6..3..."
    "4..168.." ".42..64." "5.79..5." "8..31..."},
  // Honeycomb Hollow: a lilting reed figure and low humming thirds.
  {59,8,2,Mixolydian, 0x49,0x92,0x24, .08f,.27f, "14564171",
    "3.23..5." ".46..4.1" "..57.52." "3..6.3.."
    "6.56..8." ".35..2.3" "4..7.42." "3..1.5.."},
  // Rainbow Reef: ripples on the offbeat, answered by drifting chimes.
  {64,5,7,Dorian, 0x25,0xc2,0x4a, .26f,.06f, "14627451",
    ".5..81.." "4.6..5.9" "..8.36.." "2..4.2.."
    ".7..42.." "6.8..6.4" "..5.79.." "8..3.1.."},
  // Marshmallow Mountains: long, misty gaps between calls across the valley.
  {81,1,4,Lydian, 0x41,0x18,0x80, .09f,.04f, "62153241",
    "6..38..." ".4...9.." "5..2.1.." "...75..."
    "3..58..." ".9...6.." "4..6.4.." "35..1..."},
  // Soda Springs: short runs of bubbles burst just ahead of the beat.
  {46,3,10,Major, 0x95,0x28,0x5a, .31f,.07f, "15246151",
    "1..535.8" ".7.25..2" "4.2..469" "..6.48.."
    "3..616.8" ".5.31..3" "7.5..257" "..8.35.."},
  // Mystery Manor: unhurried minor phrases circle a creaking bass.
  {73,10,1,Minor, 0x91,0x24,0x82, .11f,.19f, "15164721",
    "..15.3.." "2..7...5" ".3..21.." "6...1.3."
    "..46.8.." "7..2...4" ".6..42.." "1...5.3."},
  // Jelly Jungle: interlocking clipped replies on a swinging bass line.
  {52,8,3,Dorian, 0x69,0x94,0xb6, .34f,.15f, "41754261",
    "4..16.4." "..35.1.3" "7.2..4.7" ".5..2.5."
    "6..48.6." "..42.6.2" "3.6..8.3" ".1..53.."},
  // Peppermint Palace: bright, clipped calls followed by a high flourish.
  {55,2,7,Major, 0x51,0x2a,0x54, .19f,.23f, "14531625",
    "83..5.3." "6.48...1" "2..57.2." "35..7..."
    "85..3.1." "3.68...3" "4..62.4." "57..9..."},
  // Candy Clockworks: alternating tooth clicks and offset winding figures.
  {45,0,5,Mixolydian, 0x55,0x6a,0xdd, .15f,.32f, "12746251",
    "5.1..31." ".46.24.." "4.7..27." ".68.46.."
    "8.6..36." ".42.62.." "2.5..75." ".31.53.."},
  // Frosted Fortress: a steady march with an icy high response.
  {61,0,0,Minor, 0x59,0x84,0x66, .28f,.10f, "16574151",
    "1.5..13." "6..3.61." "5.2..57." "4.2.7..."
    "8.6..48." "5..3.15." "2.7..52." "3.5.1..."},
  // Crystal Confectionery: glassy arcing phrases above a spacious pulse.
  {68,4,9,Lydian, 0x29,0x54,0x82, .12f,.03f, "31264521",
    "7..35.8." ".5.1...3" "4..69.4." ".8..36.."
    "6..48.5." ".7.2...5" "9..64.2." ".3..81.."}
};
constexpr unsigned regions = sizeof(themes)/sizeof(themes[0]);

// DDS phase increments for A2 through G#3 at 48 kHz. Higher octaves
// are exact shifts, so the mixer never evaluates powers or trigonometry.
constexpr uint32_t steps[] = {
  9842633,10427907,11047982,11704930,12400941,13138339,
  13919586,14747287,15624207,16553270,17537579,18580418
};

struct Note {
  uint32_t phase = 0, step = 0;
  int age = 0, length = 0, attack = 0;
  float gain = 0, peak = 0, h2 = 0, h3 = 0;

  void start(const Theme& t, int degree, int octave, int life, int rise,
             float level, float second, float third) {
    int semitone = t.key + 12*(octave + degree/7) + intervals[t.mode][degree%7];
    phase = 0;
    step = steps[semitone%12] << (semitone/12);
    age = 0; length = life; attack = rise;
    gain = 0; peak = level; h2 = second; h3 = third;
  }

  void mix(float* line, const float* sine, int frames) {
    if (age >= length) return;
    ++age;
    float tail = float(length-age)/(length-attack);
    float target = age < attack ? peak*age/attack : peak*tail*tail;
    float delta = (target-gain)/frames;
    for (int i=0; i<frames; ++i) {
      const uint32_t k = phase >> 24;
      line[i] += gain * (sine[k] + h2*sine[(k*2)&255] + h3*sine[(k*3)&255]);
      phase += step;
      gain += delta;
    }
    gain = target;
  }
};

struct Track {
  unsigned region = 0, tick = 0;
  int remaining = 0, brushLeft = 0;
  float gain = 0, lastNoise = 0;
  uint32_t noise = 0x664826a3;
  Note bass, lead[2], answer[2], pad;

  void advance() {
    const Theme& t = themes[region-1];
    const int pos = tick & 7;
    const int mask = 1 << pos;
    const int degree = t.roots[(tick>>3)&7]-'1';
    const int unit = t.eighth;
    const bool secondPass = tick >= 64;
    remaining = unit + ((pos&1) ? -t.swing : t.swing);
    if (t.bass & mask) {
      int d = degree + ((pos==4 || pos==5) ? 4 : 0);
      bass.start(t,d%7,0,unit-t.swing,2,690,.33f,.09f);
    }
    if (!pos) pad.start(t,degree+2,0,8*unit,unit,285,.13f,.08f);
    const char written = t.tune[tick&63];
    if (written!='.') {
      const int d = written-'1';
      const bool soft = region==3 || region==8 || region==13 || region==15 || region==20;
      lead[pos&1].start(t,d,1,2*unit,soft ? 6 : 2,
                        pos ? 490 : 575,t.second,t.third);
    }
    // In the second verse the echo changes inversion and comes forward.
    if (t.replies & mask) {
      int d = degree + ((pos&2) ? 2 : 4) + (secondPass && pos>=4 ? 3 : 0);
      answer[pos&1].start(t,d,1,2*unit,2,secondPass ? 260 : 170,.17f,.02f);
    }
    if (t.brush & mask) brushLeft = 12;
    tick = (tick+1)&127;
  }

  // A changed region fades the old phrase before starting its own score.
  // All attacks, releases and volume changes are interpolated per sample.
  void mix(float* line, const float* sine, int frames, unsigned wanted, bool duck) {
    if (region!=wanted && gain==0) {
      *this = {};
      if (wanted<=regions) region = wanted;
    }
    if (!region) return;
    if (!remaining) advance();
    --remaining;
    bass.mix(line,sine,frames);
    pad.mix(line,sine,frames);
    for (auto& n : lead) n.mix(line,sine,frames);
    for (auto& n : answer) n.mix(line,sine,frames);
    if (brushLeft) {
      float amp = 14.f*brushLeft;
      for (int i=0; i<frames; ++i) {
        noise = noise*1664525u+1013904223u;
        float value = (int(noise>>16)-32768)/32768.f;
        line[i] += (value-lastNoise)*amp;
        lastNoise = value;
        amp -= 14.f/frames;
      }
      --brushLeft;
    }
    float target = region!=wanted ? 0 : duck ? .22f : .84f;
    float next = target;
    if (next>gain+.03f) next=gain+.03f;
    if (next<gain-.08f) next=gain-.08f;
    const float delta = (next-gain)/frames;
    for (int i=0; i<frames; ++i) { line[i] *= gain; gain += delta; }
    gain = next;
  }
};
}  // namespace Score
