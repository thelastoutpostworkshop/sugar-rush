# Build Sugar Rush

[Back to the game](../README.md)

Open the folder containing [sugar-rush.ino](../sugar-rush.ino) in VS Code with Arduino Maker Workshop. Choose the **jc4827w543c** profile and use **Compile**. To build from a terminal, run this command in the repository root.

```sh
arduino-cli compile --profile jc4827w543c .
```

[sketch.yaml](../sketch.yaml) pins Arduino-ESP32 3.3.12 and GFX Library for Arduino 1.7.0. It selects 4 MB flash, the 3 MB Huge APP partition and OPI PSRAM. The first build can take several minutes. The generated artwork is checked in, so building the sketch needs no Python tools.

## Hardware

This profile targets the capacitive GT911 version. The resistive JC4827W543R uses a different touch controller and pin assignment.

| Function | Connection |
| --- | --- |
| NV3041A, landscape | QSPI CS 45, SCK 47, D0–D3 on 21, 48, 40, 39. Backlight on 1 |
| GT911 | I²C SDA 8, SCL 4, INT 3, reset 38 |
| P7 speaker output | I²S BCLK 42, WS 2, data 41 |
| Display buffer | 261,120 bytes of PSRAM for one RGB565 frame |

## How it works

[engine.S](../engine.S) owns the board and rules. `sr_start` reads one of 30 records from [levels.h](../levels.h), seeds the generator and deals a playable board. `sr_swap` checks terrain and adjacency. `sr_boost` validates and spends a tool charge. Each call to `sr_step` advances one animation phase. The assembly handles rollback, match shapes, special swaps, chain reactions, scoring, gravity, refill, hints, dead boards, objective counters, the end-of-level bonus and star awards. [engine.h](../engine.h) defines the shared 852-byte state.

Each cell has a color and a separate power that travels with it. A Prism has color zero. The engine groups overlapping matches and keeps one new special per qualifying group. A five-candy line takes priority over a junction, then a four-candy line, then a square. A new special survives the current clear. The `born`, `fired` and `target` arrays tell the renderer where to animate creation, activation and Fin flights. `combo` identifies the pair regardless of swap order.

### Level layout

Each 80-byte record in [levels.h](../levels.h) starts with five 32-bit values for moves, color count, required score and the two higher star thresholds. A score target of zero means to finish the listed objectives. Two optional color orders follow as pairs of one-byte color IDs and counts. Seven rows of eight characters complete the record.

| Symbol | Cell |
| --- | --- |
| `.` | Open candy |
| `#` | Gap |
| `j`, `J` | One or two layers of jelly |
| `f`, `F` | One or two layers of frosting |
| `v` | Cherry |
| `c` | Chocolate |

The right panel has room for up to three simultaneous objectives. Keep the bottom of each cherry column open. The engine compacts columns in sections separated by blockers and skips gaps. Jelly stays in place. Chocolate can claim one adjacent ordinary candy after a paid turn if the player broke no chocolate. It never covers jelly or specials, takes away the last legal swap or grows beyond ten pieces.

### Display, sound and saves

[app.cpp](../app.cpp) translates gestures and schedules the phases. It stores two bits per level for the best star rating. Earlier saves keep their unlocked levels, score and sound preference. Each previously cleared level without a rating starts with one star. [screen.cpp](../screen.cpp) draws the game, [board.cpp](../board.cpp) drives the panel and [sound.cpp](../sound.cpp) synthesizes 34 effects, including ten combo cues, at 48 kHz on a separate FreeRTOS task. Consecutive pops rise in pitch. Jelly, frosting, chocolate and cherry impacts can sound alongside a combo. The game stays playable if sound initialization fails.

### Offline tests

Run the engine tests from the repository root with Python 3.10+ and the ESP32-S3 Xtensa GCC and binutils on your path.

```sh
python -B -m unittest discover -s tests -v
```

On Windows the test runner also looks in Arduino15. It assembles and links the engine, disassembles it and executes the integer instructions used by the engine in a small host interpreter. The 20 engine tests cover all 30 deals, move rejection, special creation, all ten combos, overlapping blasts, cascade scoring, gravity, dead boards, terrain, objective targeting, boosters, bonuses and last-move outcomes. An additional [campaign test](../tests/test_campaign.py) replays one winning route per level from a fixed seed. It uses only ordinary swaps through the public assembly entry points, checks every move against the budget and verifies the final goals, bonus and stars. A new layout or refill sequence may require updating a route. Display timing, touch accuracy and speaker output need a physical board.

### Serial tests with Arduino Maker Workshop

The optional **jc4827w543c-test** profile adds 16 AMW v1 checks. The default **jc4827w543c** profile omits the serial test interface. Both profiles play the same game. The test profile needs ArduinoJson 7.4.3 and defines `SUGAR_RUSH_TESTS=1` through its C++ build flags. Use **Compile** in Maker Workshop with the test profile selected for that build.

For a CLI build, supply Maker Workshop's extra flag explicitly from the repository root.

```sh
arduino-cli compile --profile jc4827w543c-test --build-property compiler.cpp.extra_flags=-DSUGAR_RUSH_TESTS=1 .
```

The diagnostic firmware announces its identity and test names at 115200 baud. It waits for an explicit test request. Discovery alone does not run a check.

| Name | What the board checks |
| --- | --- |
| `health` | Display and framebuffer startup, a fresh GT911 product ID read, preferences availability and memory statistics |
| `deals` | Repeatable seeds, level limits, opening boards, legal hints and free recovery when no move is possible |
| `swaps` | Bad coordinates, row boundaries, input during animations and exact rollback of an unproductive swap |
| `matches` | Match shapes, placement of new specials, overlapping groups and the 5× multiplier cap |
| `powers` | Single Beam, Nova, Fin and Prism activations, including edge cells and target selection |
| `combos` | All ten pairs in 60 cases covering both Beam directions, reversed swipes, corners and the middle of the board |
| `chains` | Looping blasts, indirect Prism hits, scoring each candy once and keeping newly created specials |
| `gravity` | Survivor order, refill and fall distances, including a completely empty column |
| `outcomes` | Victory and defeat after a last-move cascade, including attempts to continue a finished round |
| `terrain` | Direct and adjacent blocker damage, fruit falling through gaps, exits and chocolate growth |
| `objectives` | Layer and color counters, Fin targeting, mixed goals, star thresholds and bonus beams |
| `boosters` | Hammer targets, free switches, shuffle preservation, per-round limits and reset |
| `playthrough` | One bounded, seeded round per level using legal hints. The result must agree with all objectives and remaining moves |
| `controls` | Synthetic taps and swipes through map selection, level previews, gameplay, boosters, pause across timer rollover, retries and progress |
| `render` | 41 offscreen scenes in PSRAM, including every combo, the three map regions, objective boards, tool selection and the victory bonus. Each redraw must be repeatable, distinct from the other scenes and leave the buffer guards intact |
| `audio` | Audio task and channel setup, all 34 synthesized effects and layered impacts, stereo agreement, signal levels, cascade pitch and mute fade |

#### Running the suite

1. Use the local port discovered by Maker Workshop for this board. After an authorized upload of the test build, call `list_firmware_tests` at 115200 baud. The port can reset the board when opened.
2. Check that the announcement identifies `sugar-rush`, lists the 16 names above and reports the first 12 lowercase hex digits of the compiled ELF's SHA-256. Use the build ID from the announcement. It changes when the firmware changes.
3. Call `run_firmware_test_suite` with the same sketch, port, baud rate, firmware and build, using the 16 names in table order. Each takes an empty parameter object. Allow 60 seconds for discovery and the suite. A single named check is available via `run_firmware_test`.
4. Check that the suite completed and all 16 results are `passed`. Report any failed, skipped or missing names and the returned messages. The transport can succeed even if an individual check fails.

If panel startup fails, the test interface remains available. Health reports the failure and the audio check is skipped because startup never reached the audio driver.

The checks use private game state and leave the player's saved scores, unlocked levels and mute preference alone. Rendering happens offscreen and the audio probe stays silent. Physical touch accuracy, LCD appearance and speaker quality still need hands-on verification.

### Artwork

[tools/candies.py](../tools/candies.py) generates the six sprites in `candies.h`. [tools/art.py](../tools/art.py) generates the backgrounds and UI glyphs in `art.h`. [tools/powers.py](../tools/powers.py) generates the Beam and Nova overlays, six fish and the Prism in `powers_art.h`. [tools/world.py](../tools/world.py) generates the map landscapes, markers, tools and terrain in `world_art.h`. To regenerate the artwork, run all four scripts with Python and Pillow 12. The wordmark uses a locally installed Cooper Black face by default. Set `SUGAR_TITLE_FONT` to a local TrueType font path to change the lettering.
