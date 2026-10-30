# Module: `engine`

- **CMake target:** `engine`, alias `beatrix::engine` (`src/engine/CMakeLists.txt`)
- **Namespace / include path:** `beatrix`, `beatrix/engine/...`

## Purpose

Will turn the [`model`](model.md) into sound: transport and step clock, instruments, mixer and offline WAV render (see [architecture.md](../architecture.md#modules)). Today it contains only the window title helper; no audio code exists yet.

## Public API

| Type / function            | Header                                           | Does                                                              |
| -------------------------- | ------------------------------------------------ | ----------------------------------------------------------------- |
| `beatrix::windowTitle()`   | `src/engine/include/beatrix/engine/WindowTitle.h` | Returns `productName() + " " + productVersion()`, e.g. `Beatrix 0.1.0` |

## Dependencies

| Depends on       | Why                                                                                   |
| ---------------- | ------------------------------------------------------------------------------------- |
| `beatrix::model` | `productName()`, `productVersion()`; brings `beatrix::juce` with it (all JUCE modules are compiled once in `beatrix_juce`, `cmake/JuceModules.cmake`) |

Used by: `gui` (`beatrix_gui`), the `app` executable (`Main.cpp` sets the window title) and `beatrix_tests`.

## Threading and real-time rules

Not used on the audio thread yet. Once audio code lands, the [Real-Time Rules](../architecture.md#real-time-rules) apply: no locks, allocation or I/O on the audio thread.

## Tests

| Test file                            | Covers                                       |
| ------------------------------------ | -------------------------------------------- |
| `tests/unit/WindowTitleTests.cpp`    | Title contains the product name and version  |

Part of the 90% line and branch coverage gate and of mutation testing.

## Status and open issues

Implemented: window title only. Planned:

- #30 – sample-accurate step clock
- #32, #33, #58 – load samples and play them on active steps as one-shots
- #41, #42 – synth oscillator, envelope and filter
- #57 – render active steps through an instrument interface
- #59 – lock-free project snapshots for the audio thread
- #37, #38, #39 – volume, pan, mute and solo
- #47 – export to WAV
