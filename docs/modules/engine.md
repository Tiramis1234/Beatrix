# Module: `engine`

- **CMake target:** `engine`, alias `beatrix::engine` (`src/engine/CMakeLists.txt`)
- **Namespace / include path:** `beatrix`, `beatrix/engine/...`

## Purpose

Turns the [`model`](model.md) into sound. Today it holds the sample-accurate step clock, the `Instrument` interface, the `Engine` that starts the instruments on the active steps of a project and mixes their output into a buffer, and the window title helper. The only concrete instrument is the one-shot `SamplerInstrument`, created by `createInstrument`. There is no sample loading, no mixer processing, no audio device output and no WAV render yet (see [architecture.md](../architecture.md#modules) and [Status and open issues](#status-and-open-issues)).

## Public API

| Type / function            | Header                                           | Does                                                              |
| -------------------------- | ------------------------------------------------ | ----------------------------------------------------------------- |
| `beatrix::windowTitle()`   | `src/engine/include/beatrix/engine/WindowTitle.h` | Returns `productName() + " " + productVersion()`, e.g. `Beatrix 0.1.0` |
| `beatrix::StepClock`, `beatrix::StepEvent` | `src/engine/include/beatrix/engine/StepClock.h` | `prepare(sampleRate)`, `setTempo(bpm)`, `reset()`; `advance(numSamples, events)` writes a `StepEvent { sampleOffset, step }` for every 1/16 step that starts in the block and returns how many |
| `beatrix::Instrument`      | `src/engine/include/beatrix/engine/Instrument.h` | Abstract sound source of one channel: `prepare(sampleRate, maximumBlockSize)`, `update(const Channel&)`, `noteOn()`, `noteOff()`, `render(buffer, startSample, numSamples)` |
| `beatrix::Engine`          | `src/engine/include/beatrix/engine/Engine.h`     | `prepare(sampleRate, maximumBlockSize)`, `setProject(project)`, `setInstrument(channelIndex, instrument)`, `play()`, `stop()`, `isPlaying()`, `playheadStep()`, `render(buffer, numSamples)` |
| `beatrix::SamplerInstrument` | `src/engine/include/beatrix/engine/SamplerInstrument.h` | An `Instrument` that plays a sample once per `noteOn`: `setSample(std::shared_ptr<const juce::AudioBuffer<float>>)` plus the `Instrument` methods |
| `beatrix::createInstrument()` | `src/engine/include/beatrix/engine/InstrumentFactory.h` | `createInstrument(const Channel&)` returns a new `SamplerInstrument` for a sampler channel and `nullptr` for a synth channel (the synth is #41) |

`StepClock` places step 0 at sample 0 after `reset()` (also called by `prepare`). A step is `sampleRate * 60 / bpm / 4` samples long and starts on the first sample at or after its exact start, e.g. 0, 5513, 11025 at 120 BPM and 44.1 kHz. Positions are the same for any block size and do not drift; `setTempo` takes effect from the next step; steps wrap from 15 to 0. Before `prepare` and `setTempo` it runs at 44.1 kHz and `Project::defaultTempo`. Events that do not fit `events` are dropped while the clock keeps counting. See [ADR-0017](../adr/0017-sample-accurate-step-clock.md).

`Engine::render` clears the first `numSamples` samples of the buffer, then adds the output of the instruments to its channels 0 and 1. While stopped it only clears. While playing it hands the project tempo to the `StepClock` and calls `update` on every instrument, once per block and before any note. It splits the block at the step starts: it renders every instrument up to the step, then closes the open notes and starts those of the channels whose step is on, so a note starts on the exact sample of its step and no empty segment is rendered. A note lasts one step: `noteOff` comes at the next step start even if that step is off, and before the `noteOn` of the same sample when two active steps follow each other. A channel without an instrument stays silent, and instruments of channels beyond the project's channel count are ignored. `Instrument::render` adds to the buffer and never replaces it, so instruments know nothing about each other.

`play()` starts at the first step and does nothing while playing. `stop()` ends playback; the next `render` sends `noteOff` to the notes that are still open and resets the clock, so the next `play()` starts at the first step again. Stopping a stopped engine has no visible effect. `playheadStep()` returns -1 while stopped, 0 right after `play()`, and then the step (0 to 15) that started last. `setInstrument` takes over the instrument, prepares it right away and replaces the one on that channel (the old one is destroyed without a `noteOff`); `nullptr` removes it, and an index outside `0` to `Project::maxChannels - 1` is ignored and the instrument is destroyed (debug builds assert). Before `prepare` the engine assumes 44.1 kHz and blocks of 512 samples. `numSamples` must not exceed the maximum block size given to `prepare` or the size of the buffer, and the buffer needs at least two channels; debug builds assert this. See [ADR-0023](../adr/0023-instrument-interface.md).

`SamplerInstrument` has one voice. `noteOn` starts the sample from its first frame and cuts the voice that was playing; `noteOff` is ignored, so the sample always plays to its end and then stops. `update` takes `SamplerParams::gainDb` from the channel (`minGainDb` is silence, not -60 dB) and `render` adds the sample, scaled by that gain, to both output channels; a mono sample is played on both. Without a sample (or with a buffer that has no channels) it is silent. The sample must already be at the engine sample rate: there is no resampling or pitch. `setSample` stops the voice and is meant for use before playback; making it safe during playback is #59. `createInstrument` does not load a file (#32), so `Channel::sampler().samplePath` is not used yet. See [ADR-0026](../adr/0026-sampler-instrument.md).

## Dependencies

| Depends on       | Why                                                                                   |
| ---------------- | ------------------------------------------------------------------------------------- |
| `beatrix::model` | `productName()`, `productVersion()`, `stepsPerPattern`, `Project::defaultTempo`; `Project` (tempo, channel count, channels, `Project::maxChannels`) and `Channel` (its `Pattern`, and the argument of `Instrument::update`) for `Engine` and `Instrument` |
| JUCE (through `beatrix::model` and `beatrix::juce`) | `juce::AudioBuffer` from `juce_audio_basics` in `Engine` and `Instrument`; `juce::String` and `jassert` from `juce_core`. `engine` has no JUCE link of its own: `beatrix::model` brings `beatrix::juce` with it, and all JUCE modules are compiled there once (`cmake/JuceModules.cmake`) |

Used by: `gui` (`beatrix_gui`), the `app` executable (`Main.cpp` sets the window title) and `beatrix_tests`.

## Threading and real-time rules

`Engine::render` and the `Instrument` methods `update`, `noteOn`, `noteOff` and `render` run on the audio thread. `Instrument::prepare` runs on the thread that calls `Engine::prepare` or `Engine::setInstrument`. The [Real-Time Rules](../architecture.md#real-time-rules) apply to all audio code.

- **Shared with the message thread:** only `play()`, `stop()`, `isPlaying()` and `playheadStep()` may be called while `render` runs. They use three atomics: `playing`, `restartRequested` and `playhead`. The clock, the open notes, the project and the instruments belong to the audio thread. `StepClock` is not thread-safe, so `stop()` does not reset it: it sets `restartRequested` and the next `render` does the reset.
- **Not safe during rendering:** `prepare`, `setProject` and `setInstrument` are plain setters. Call them only while no block is being rendered. Making them safe is #59.
- **No locks, allocations or I/O in `render`:** instruments, open notes and step events live in fixed arrays, and the project is read without copying. A `static_assert` checks that `std::atomic<bool>` and `std::atomic<int>` are lock-free. No test checks the rest; code review does.
- **At most 16 step events per block:** a block longer than 16 steps loses the starts beyond the 16th because `StepClock` drops them.
- **Tail after `stop()`:** the engine sends `noteOff` to the open notes and then calls the instrument no more until the next `play()`. An instrument that ignores `noteOff` (for example a one-shot sample) keeps its voice position and may finish its old tail after the next `play()`. `SamplerInstrument` does this: only a new `noteOn` cuts the tail.
- **Playhead after a quick `stop()` and `play()`:** `playheadStep()` may show the previous step until the next block starts.

`StepClock::advance` does not lock, allocate or do I/O. `StepClock` itself is not thread-safe: `setTempo` and `advance` must be called from the same thread, which is the audio thread inside `Engine::render`.

## Tests

| Test file                            | Covers                                       |
| ------------------------------------ | -------------------------------------------- |
| `tests/unit/WindowTitleTests.cpp`    | Title contains the product name and version  |
| `tests/unit/StepClockTests.cpp`      | Step positions at 44.1 and 48 kHz, any block size, no drift, tempo changes, wrap, reset, defaults, full event buffer |
| `tests/unit/EngineRenderTests.cpp`   | `Engine` with fake instruments: silence while stopped, `play`/`stop`, block split at step starts, output added to a cleared buffer, `noteOn` on the step sample and not on inactive steps, tempo and sample rate, `noteOff` one step later and before the next `noteOn`, restart at the first step after `stop`, `noteOff` to open notes on `stop`, playhead, `update` once per block, `prepare` reaching every instrument, missing instruments and channels beyond the project, invalid channel index, replacing and removing instruments |
| `tests/unit/SamplerInstrumentTests.cpp` | `SamplerInstrument` on synthetic buffers: silence before the first note, playback from the first sample, adding into the given range, reaching the end across blocks, retrigger cutting the voice, `noteOff` ignored, gain (including `minGainDb`), mono on both channels, no sample, a sample without channels, an empty sample, replacing the sample |
| `tests/unit/InstrumentFactoryTests.cpp` | `createInstrument`: a sampler for sampler channels, a new instrument on every call, `nullptr` for synth channels |
| `tests/unit/support/FakeInstrument.h` | Test double used by `EngineRenderTests.cpp`: records every `update`, `noteOn`, `noteOff` and `render` call with the sample position it happens at, and adds a constant level to both output channels |

Part of the 90% line and branch coverage gate and of mutation testing. The real-time rules of `Engine::render` are not covered by a test.

## Status and open issues

Implemented: window title, sample-accurate step clock (#30), instrument interface and engine render (#57), one-shot sampler instrument and `createInstrument` (#58). Planned:

- #32, #33 – load sample files for the sampler
- #41, #42 – synth oscillator, envelope and filter
- #59 – lock-free project snapshots for the audio thread
- #37, #38, #39 – volume, pan, mute and solo
- #47 – export to WAV
