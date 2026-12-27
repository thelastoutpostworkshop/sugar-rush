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

[engine.S](../engine.S) owns the board and rules. `sr_start` seeds the generator and deals a playable board. `sr_swap` checks adjacency and starts a swap. Each call to `sr_step` advances one animation phase. The assembly handles rollback, match shapes, special swaps, chain reactions, scoring, gravity, refill, hints, dead boards and round outcomes. [engine.h](../engine.h) defines the shared 572-byte state.

Each cell has a color and a separate power that travels with it. A Prism has color zero. The engine groups overlapping matches and keeps one new special per qualifying group. A five-candy line takes priority over a junction, then a four-candy line, then a square. A new special survives the current clear. The `born`, `fired` and `target` arrays tell the renderer where to animate creation, activation and Fin flights. `combo` identifies the pair regardless of swap order.

[app.cpp](../app.cpp) translates gestures and schedules the phases. [screen.cpp](../screen.cpp) draws the game, [board.cpp](../board.cpp) drives the panel and [sound.cpp](../sound.cpp) synthesizes 24 effects, including ten combo cues, at 48 kHz on a separate FreeRTOS task. Consecutive pops rise in pitch. The game stays playable if sound initialization fails.

### Offline tests

Run the engine tests from the repository root with Python 3.10+ and the ESP32-S3 Xtensa GCC and binutils on your path.

```sh
python tests/test_engine.py -v
```

On Windows the test runner also looks in Arduino15. It assembles and links the engine, disassembles it and executes the integer instructions used by the engine in a small host interpreter. The suite checks legal deals, move rejection, special creation, all ten combos, overlapping blasts, cascade scoring, gravity, dead boards and last-move outcomes. Display timing, touch accuracy and speaker output need a physical board.

### Serial tests with Arduino Maker Workshop

The optional **jc4827w543c-test** profile adds 13 AMW v1 checks. The default **jc4827w543c** profile omits the serial test interface. Both profiles play the same game. The test profile needs ArduinoJson 7.4.3 and defines `SUGAR_RUSH_TESTS=1` through its C++ build flags. Use **Compile** in Maker Workshop with the test profile selected for that build.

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
| `playthrough` | One bounded, seeded round per level using legal hints. Both wins and losses are valid when the result agrees with the score |
| `controls` | Synthetic taps and swipes through the game controller, including pause across timer rollover, retry and unlocking a level |
| `render` | 23 offscreen scenes in PSRAM, including every combo. Each redraw must be repeatable, distinct from the other scenes and leave the buffer guards intact |
| `audio` | Audio task and channel setup, all 24 synthesized effects, stereo agreement, signal levels, cascade pitch and mute fade |

#### Running the suite

1. Use the local port discovered by Maker Workshop for this board. After an authorized upload of the test build, call `list_firmware_tests` at 115200 baud. The port can reset the board when opened.
2. Check that the announcement identifies `sugar-rush`, lists the 13 names above and reports the first 12 lowercase hex digits of the compiled ELF's SHA-256. Use the build ID from the announcement. It changes when the firmware changes.
3. Call `run_firmware_test_suite` with the same sketch, port, baud rate, firmware and build, using the 13 names in table order. Each takes an empty parameter object. Allow 60 seconds for discovery and the suite. A single named check is available via `run_firmware_test`.
4. Check that the suite completed and all 13 results are `passed`. Report any failed, skipped or missing names and the returned messages. The transport can succeed even if an individual check fails.

If panel startup fails, the test interface remains available. Health reports the failure and the audio check is skipped because startup never reached the audio driver.

The checks use private game state and leave the player's saved scores, unlocked levels and mute preference alone. Rendering happens offscreen and the audio probe stays silent. Physical touch accuracy, LCD appearance and speaker quality still need hands-on verification.

### Artwork

[tools/candies.py](../tools/candies.py) generates the six sprites in `candies.h`. [tools/art.py](../tools/art.py) generates the backgrounds and UI glyphs in `art.h`. [tools/powers.py](../tools/powers.py) generates the Beam and Nova overlays, six fish and the Prism in `powers_art.h`. To regenerate the artwork, run all three scripts with Python and Pillow 12. The wordmark uses a locally installed Cooper Black face by default. Set `SUGAR_TITLE_FONT` to a local TrueType font path to change the lettering.
