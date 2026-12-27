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

[engine.S](../engine.S) owns the board and rules. `sr_start` seeds the generator and deals a playable board. `sr_swap` checks adjacency and starts a swap. Each call to `sr_step` advances one animation phase. It handles rollback, line and color clears, scoring, gravity, refill, hint search, dead boards and round outcomes. [engine.h](../engine.h) defines the shared 232-byte state.

[app.cpp](../app.cpp) translates gestures and schedules the phases. [screen.cpp](../screen.cpp) draws the game, [board.cpp](../board.cpp) drives the panel and [sound.cpp](../sound.cpp) synthesizes nine effects at 48 kHz on a separate FreeRTOS task. Consecutive pops rise in pitch. The game stays playable if sound initialization fails.

### Offline tests

Run the engine tests from the repository root with Python 3.10+ and the ESP32-S3 Xtensa GCC and binutils on your path.

```sh
python tests/test_engine.py -v
```

On Windows the test runner also looks in Arduino15. It assembles and links the engine, disassembles it and executes the integer instructions used by the engine in a small host interpreter. The suite checks legal deals, move rejection, special clears, cascade scoring, gravity, dead boards and last-move outcomes. Display timing, touch accuracy and speaker output need a physical board.

### Artwork

[tools/candies.py](../tools/candies.py) generates the six sprites in `candies.h`. [tools/art.py](../tools/art.py) generates the backgrounds and UI glyphs in `art.h`. To regenerate them, run both scripts with Python and Pillow 12. The wordmark uses a locally installed Cooper Black face by default. Set `SUGAR_TITLE_FONT` to a local TrueType font path to change the lettering.
