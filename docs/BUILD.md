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

[engine.S](../engine.S) owns the board, movement, matches, special interactions, scoring and objectives. The assembler includes [adventure_rules.h](../adventure_rules.h) for boss attacks, directional lanes, machines, recipes, glaze and stage transitions. It loads [progress_rules.h](../progress_rules.h) for the campaign, daily deal, difficulty, tools, shop, wheel, chests, badges and streaks. [engine.h](../engine.h) defines the 1,664-byte game state and 288-byte progress record shared with C++.

- `sr_start` builds a playable board from a level number and seed. `sr_open` sets up a campaign or daily round. Hard removes one quarter of the move budget, rounded down. Extreme also removes one eighth, rounded down. Daily challenges derive both level and seed from the day and skip streak powers and difficulty adjustments.
- `sr_swap` checks adjacency, fences and terrain. `sr_tool` uses a free charge before spending inventory on a successful `sr_boost`. `sr_step` advances a phase, including rollback, cascades, chocolate, conveyors and the final bonus. `sr_hint` ranks legal swaps by their relevance to the remaining goals, with a local estimate for follow-up matches after a fall.
- `sr_launch` charges for a selected starting power. `sr_continue` handles a single five-move extension. An eligible loss stays pending until the player retries or leaves. The bonus skip function `sr_skip` runs the same assembly transitions, preserving the score and final stars. `sr_outfit` checks costume unlocks.
- `sr_record` settles each finished round once. `sr_buy`, `sr_chest` and `sr_spin` update the player's balance and inventory. Each daily reward checks the last claimed day.

Each candy carries its color, power and optional item. A Prism has color zero. The engine groups overlapping matches and keeps one special per qualifying group. A five-candy line takes priority over a junction, then a four-candy line, then a square. A new special survives the current clear. The renderer reads `born`, `fired`, `target` and `delay` to show creation, activation, Fin flights and chain timing. A Nova leaves an `echo` for the next refill. `source` tracks motion between cells, including diagonal falls and conveyor steps.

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
| `a` | Caged candy |
| `k`, `t` | Key and locked chest |
| `p`, `q` | Portal entrance and exit |
| `b` | Top left of a clockwise 3×2 belt |
| `x` | Candy with a ten-move bomb |
| `\|`, `-` | Fence to the right or below |
| `g` | Chocolate generator |
| `u` | Gate tied to the first color order |
| `h`, `r`, `m` | Honey cage, cycling candy, mystery candy |
| `3`, `4`, `5` | Extra layers over a frosting cell |
| `P`, `Q` | Second portal entrance and exit |
| `z`, `s` | Glaze source and hidden cub |
| `d`, `e`, `w` | Dispensers for powers, bombs and shells |

[adventure.h](../adventure.h) contains 110 four-byte objective records. The first 100 apply to levels 101–200 and the last ten to the second stages of 191–200. Each stores the quest type, count, ordered combo code and gravity mode. Gravity modes 0–4 mean down, up, left, right and alternating vertical lanes. The ten extra boards follow the same 80-byte format as the main campaign. The assembly carries the remaining moves, score, bonus tool availability and round history into the second board.

Use up to three simultaneous objectives, plus boss health. Keep each cherry's exit clear of gaps and generators. Keep the belt free of obstacles and pair each portal with its exit. The [layout checks](../tests/test_campaign.py) enforce the record constraints. Jelly stays on the board as candy moves. Gaps let candy fall through. An ordinary chocolate square can spread after a paid turn that clears no chocolate. Generators have a second-turn growth cycle and stop once the chocolate is gone.

### Display, sound and saves

[app.cpp](../app.cpp) handles gestures, animation timing, the offline clock and storage. A straight swipe commits at 15 pixels while held or 10 pixels on release. A near-diagonal contact must travel farther to commit. The first redraw is deferred for 18 ms so the controller can poll again during a short swipe. The `sugar-rush` preferences namespace stores progress in `campaign4`. It stores master volume, channel levels, mute, music, difficulty, costume and tutorial history separately. The `volume` key stores the last audible percentage, defaulting to 100. Slider drags preview the volume immediately and write preferences on release. When the new record is absent, it can import a 188-byte `campaign3` save, moving the 22 progress words after the larger star array. Earning stars on level 100 opens 101. It also reads the older 30-level star mask, unlocks and best score. Previously cleared puzzles without a rating receive one star. A new calendar starts at the build date. It advances from elapsed powered time, defers rollover during a spin or daily game and can be adjusted under **Rewards → Day**. No network is required.

[screen.cpp](../screen.cpp) draws the game. [board.cpp](../board.cpp) drives the panel. [sound.cpp](../sound.cpp) mixes 47 synthesized effect variants, 20 original region themes from [score.h](../score.h) and five spoken lines from [callouts.h](../callouts.h) and [cheers.h](../cheers.h) at 48 kHz on a separate FreeRTOS task. Music, effects and speech have independent gains. The master gain ramps over one 5 ms block after mixing. A setting of 100% preserves the original levels. The speech data is mono PCM at 24 kHz. [tools/callouts.py](../tools/callouts.py) uses FFmpeg to trim and repack a matching source recording. The generated data is included so a firmware build needs no recording or audio tools. The game stays playable if sound startup fails.

### Offline tests

Run the engine tests from the repository root with Python 3.10+ and the ESP32-S3 Xtensa GCC and binutils on your path.

```sh
python -B -m unittest discover -s tests -v
```

On Windows the test runner also looks in Arduino15. It assembles and links the engine, disassembles it and executes the integer instructions used by the engine in a small host interpreter. The interpreter fills unused memory with a nonzero pattern and rejects accidental low-memory references.

The 48 tests include 37 [engine checks](../tests/test_engine.py), eight [progress checks](../tests/test_progress.py) and three [campaign checks](../tests/test_campaign.py). The campaign checks verify board layouts, balance statistics and map ratings. The winning-route test replays a fixed-seed winning route on every level through the public assembly functions. It checks each move against the budget and verifies the final goals, unused boosters, bonus and stars. A change to a layout, gravity or refill sequence can require a new route.

### Campaign simulation

The [balance report](../tests/balance.csv) uses 200 starting seeds per level, for 40,000 attempts. The simulator takes the recommended move, resolves all cascades and repeats until victory or defeat. It uses no purchases, streak gifts, continues or tools. The tuned campaign produced 28,612 wins. These numbers measure the hint strategy. Human players may find different moves.

Use a C99 compiler alongside the Xtensa toolchain for the faster [native backend](../tests/native_xtensa.py). It translates the disassembled integer instructions for the host. The simulation checks a sample against the reference interpreter.

```sh
python -B tests/simulate.py --ratings difficulty.h
```

For a Windows Xtensa installation and a Linux C compiler, export the disassembly on Windows and run the second step under WSL.

```sh
python -B tests/simulate.py --export build/campaign.txt
wsl python3 -B tests/simulate.py --dump build/campaign.txt --ratings difficulty.h
```

The [map ratings](../difficulty.h) use the win rate on Normal mode. A rate below 25% gives two exclamation marks and a rate from 25% to below 50% gives one. The other boards have no mark. The report includes remaining moves across all attempts and separately for wins. A board gets a variability flag when at least 10% of attempts lose and at least 10% win with a third or more of the move budget unspent. This flags boards for review without assuming that a particular deal is impossible.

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
| `terrain` | Blocker damage, cherry exits, chocolate, cages, keys, chests, bombs, gates, generators, portals, fences, conveyors, diagonal falls, Nova echoes, bosses, glaze, frosting, multi-stage rules and directional gravity |
| `objectives` | Layer and color counters, Fin targeting, mixed goals, star thresholds and bonus beams |
| `boosters` | Tool limits, inventory, shop, payouts, streak rewards, badges, chests, daily prizes, repeat claims, starting powers and continues |
| `playthrough` | One bounded, seeded round on each of 200 levels using legal hints. Checks wins and losses against objectives, remaining moves and expired bombs |
| `controls` | 140 simulated gestures through maps, previews, dragging, boosters, short swipes, pause, retries, world introductions, tutorials, rewards, costumes and the mixer, plus legacy progress migration |
| `render` | 129 offscreen scenes in PSRAM, including the mixer, all 20 maps, lessons, boss fights, combos, objectives, belt motion, the wheel, shop, calendar and bonus. Each redraw must be repeatable, distinct from the other scenes and leave the buffer guards intact |
| `audio` | Audio task and channel setup, 47 effect variants, 20 themes, five spoken lines, three channel controls, layered impacts, stereo agreement, signal levels, cascade pitch, mute fade, volume limits and gain ramps |

#### Running the suite

1. Use the local port discovered by Maker Workshop for this board. After an authorized upload of the test build, call `list_firmware_tests` at 115200 baud. The port can reset the board when opened.
2. Check that the announcement identifies `sugar-rush`, lists the 16 names above and reports the first 12 lowercase hex digits of the compiled ELF's SHA-256. Use the build ID from the announcement. It changes when the firmware changes.
3. Call `run_firmware_test_suite` with the same sketch, port, baud rate, firmware and build, using the 16 names in table order. Each takes an empty parameter object. Allow 60 seconds for discovery and 120 seconds for the suite. A single named check is available via `run_firmware_test`.
4. Check that the suite completed and all 16 results are `passed`. Report any failed, skipped or missing names and the returned messages. The transport can succeed even if an individual check fails.

If panel startup fails, the test interface remains available. Health reports the failure and the audio check is skipped because startup never reached the audio driver.

The checks use private game state and leave the player's saved scores, unlocked levels and sound settings alone. Rendering happens offscreen and the audio probe stays silent. Physical touch accuracy, LCD appearance and speaker quality still need hands-on verification.

### Artwork

[tools/candies.py](../tools/candies.py) generates the six sprites in `candies.h`. [tools/art.py](../tools/art.py) generates the backgrounds and UI glyphs in `art.h`. [tools/powers.py](../tools/powers.py) generates the Beam and Nova overlays, six fish and the Prism in `powers_art.h`. [tools/world.py](../tools/world.py) generates the map landscapes, markers, tools and terrain in `world_art.h`. [tools/expansion.py](../tools/expansion.py) generates worlds four through ten, new terrain, reward icons, praise and wheel in `expansion.h`. [tools/adventure.py](../tools/adventure.py) creates the last ten landscapes, Pip, the Baron and the new terrain in `story_art.h`. To regenerate the artwork, run all six scripts with Python and Pillow 12. The wordmark uses a locally installed Cooper Black face by default. Set `SUGAR_TITLE_FONT` to a local TrueType font path to change the lettering.
