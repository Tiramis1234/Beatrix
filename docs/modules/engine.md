# Module: `engine`

- **CMake target:** `engine`, alias `beatrix::engine` (`src/engine/CMakeLists.txt`)
- **Namespace / include path:** `beatrix`, `beatrix/engine/...`

## Purpose

Will turn the [`model`](model.md) into sound: transport and step clock, instruments, mixer and offline WAV render (see [architecture.md](../architecture.md#modules)). Today it contains the sample-accurate step clock and the window title helper; instruments and audio output are not implemented yet.

## Public API

| Type / function            | Header                                           | Does                                                              |
| -------------------------- | ------------------------------------------------ | ----------------------------------------------------------------- |
| `beatrix::windowTitle()`   | `src/engine/include/beatrix/engine/WindowTitle.h` | Returns `productName() + " " + productVersion()`, e.g. `Beatrix 0.1.0` |
| `beatrix::StepClock`, `beatrix::StepEvent` | `src/engine/include/beatrix/engine/StepClock.h` | `prepare(sampleRate)`, `setTempo(bpm)`, `reset()`; `advance(numSamples, events)` writes a `StepEvent { sampleOffset, step }` for every 1/16 step that starts in the block and returns how many |

`StepClock` places step 0 at sample 0 after `reset()` (also called by `prepare`). A step is `sampleRate * 60 / bpm / 4` samples long and starts on the first sample at or after its exact start, e.g. 0, 5513, 11025 at 120 BPM and 44.1 kHz. Positions are the same for any block size and do not drift; `setTempo` takes effect from the next step; steps wrap from 15 to 0. Before `prepare` and `setTempo` it runs at 44.1 kHz and `Project::defaultTempo`. Events that do not fit `events` are dropped while the clock keeps counting. See [ADR-0017](../adr/0017-sample-accurate-step-clock.md).

## Dependencies

| Depends on       | Why                                                                                   |
| ---------------- | ------------------------------------------------------------------------------------- |
| `beatrix::model` | `productName()`, `productVersion()`, `stepsPerPattern`, `Project::defaultTempo`; brings `beatrix::juce` with it (all JUCE modules are compiled once in `beatrix_juce`, `cmake/JuceModules.cmake`) |

Used by: `gui` (`beatrix_gui`), the `app` executable (`Main.cpp` sets the window title) and `beatrix_tests`.

## Threading and real-time rules

`StepClock::advance` is meant for the audio thread: it does not lock, allocate or do I/O. `StepClock` itself is not thread-safe; `setTempo` and `advance` are called from the same thread (handing the tempo over from the GUI is #59). The [Real-Time Rules](../architecture.md#real-time-rules) apply to all audio code.

## Tests

| Test file                            | Covers                                       |
| ------------------------------------ | -------------------------------------------- |
| `tests/unit/WindowTitleTests.cpp`    | Title contains the product name and version  |
| `tests/unit/StepClockTests.cpp`      | Step positions at 44.1 and 48 kHz, any block size, no drift, tempo changes, wrap, reset, defaults, full event buffer |

Part of the 90% line and branch coverage gate and of mutation testing.

## Status and open issues

Implemented: window title, sample-accurate step clock (#30). Planned:

- #32, #33, #58 – load samples and play them on active steps as one-shots
- #41, #42 – synth oscillator, envelope and filter
- #57 – render active steps through an instrument interface
- #59 – lock-free project snapshots for the audio thread
- #37, #38, #39 – volume, pan, mute and solo
- #47 – export to WAV
