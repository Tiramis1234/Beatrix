# Module: `engine`

- **CMake target:** `engine`, alias `beatrix::engine` (`src/engine/CMakeLists.txt`)
- **Namespace / include path:** `beatrix`, `beatrix/engine/...`

## Purpose

Turns the [`model`](model.md) into sound. Today it holds the sample-accurate step clock, the `Instrument` interface, the `Engine` that starts the instruments on the active steps of a project and mixes their output into a buffer, and the window title helper. It applies the volume of each channel and of the master. There are no concrete instruments, no pan, mute or solo, no audio device output and no WAV render yet (see [architecture.md](../architecture.md#modules) and [Status and open issues](#status-and-open-issues)).

## Public API

| Type / function            | Header                                           | Does                                                              |
| -------------------------- | ------------------------------------------------ | ----------------------------------------------------------------- |
| `beatrix::windowTitle()`   | `src/engine/include/beatrix/engine/WindowTitle.h` | Returns `productName() + " " + productVersion()`, e.g. `Beatrix 0.1.0` |
| `beatrix::StepClock`, `beatrix::StepEvent` | `src/engine/include/beatrix/engine/StepClock.h` | `prepare(sampleRate)`, `setTempo(bpm)`, `reset()`; `advance(numSamples, events)` writes a `StepEvent { sampleOffset, step }` for every 1/16 step that starts in the block and returns how many |
| `beatrix::Instrument`      | `src/engine/include/beatrix/engine/Instrument.h` | Abstract sound source of one channel: `prepare(sampleRate, maximumBlockSize)`, `update(const Channel&)`, `noteOn()`, `noteOff()`, `render(buffer, startSample, numSamples)` |
| `beatrix::MixerTrackProcessor` | `src/engine/include/beatrix/engine/MixerTrackProcessor.h` | `prepare(sampleRate)`; `process(buffer, startSample, numSamples, track)` multiplies a stereo range in place by the gain of `track.volumeDb` (`minGainDb` is silence, up to +6 dB), smoothed over 20 ms |
| `beatrix::Engine`          | `src/engine/include/beatrix/engine/Engine.h`     | `prepare(sampleRate, maximumBlockSize)`, `setProject(project)`, `setInstrument(channelIndex, instrument)`, `play()`, `stop()`, `isPlaying()`, `playheadStep()`, `render(buffer, numSamples)` |

`StepClock` places step 0 at sample 0 after `reset()` (also called by `prepare`). A step is `sampleRate * 60 / bpm / 4` samples long and starts on the first sample at or after its exact start, e.g. 0, 5513, 11025 at 120 BPM and 44.1 kHz. Positions are the same for any block size and do not drift; `setTempo` takes effect from the next step; steps wrap from 15 to 0. Before `prepare` and `setTempo` it runs at 44.1 kHz and `Project::defaultTempo`. Events that do not fit `events` are dropped while the clock keeps counting. See [ADR-0017](../adr/0017-sample-accurate-step-clock.md).

`Engine::render` clears the first `numSamples` samples of the buffer, then writes the mix to its channels 0 and 1. While stopped it only clears. While playing it hands the project tempo to the `StepClock` and calls `update` on every instrument, once per block and before any note. It splits the block at the step starts: it renders every instrument up to the step, then closes the open notes and starts those of the channels whose step is on, so a note starts on the exact sample of its step and no empty segment is rendered. A note lasts one step: `noteOff` comes at the next step start even if that step is off, and before the `noteOn` of the same sample when two active steps follow each other. A channel without an instrument stays silent, and instruments of channels beyond the project's channel count are ignored. `Instrument::render` adds to its buffer and never replaces it, so instruments know nothing about each other.

**Mixing:** every channel with an instrument renders into its own preallocated stereo buffer (sized in `prepare`, and in the constructor for the defaults). At the end of the block the engine applies the `MixerTrackProcessor` of the channel with `Channel::mixer()`, adds the result to the output, and applies the master processor with `Project::master()` to the sum last. The gain is `decibelsToGain(volumeDb, minGainDb)` and follows the volume in a 20 ms linear ramp, so a change makes no click; the first block after `prepare` takes the volume at once. See [ADR-0025](../adr/0025-track-and-master-volume.md).

`play()` starts at the first step and does nothing while playing. `stop()` ends playback; the next `render` sends `noteOff` to the notes that are still open and resets the clock, so the next `play()` starts at the first step again. Stopping a stopped engine has no visible effect. `playheadStep()` returns -1 while stopped, 0 right after `play()`, and then the step (0 to 15) that started last. `setInstrument` takes over the instrument, prepares it right away and replaces the one on that channel (the old one is destroyed without a `noteOff`); `nullptr` removes it, and an index outside `0` to `Project::maxChannels - 1` is ignored and the instrument is destroyed (debug builds assert). Before `prepare` the engine assumes 44.1 kHz and blocks of 512 samples. `numSamples` must not exceed the maximum block size given to `prepare` or the size of the buffer, and the buffer needs at least two channels; debug builds assert this. See [ADR-0023](../adr/0023-instrument-interface.md).

## Dependencies

| Depends on       | Why                                                                                   |
| ---------------- | ------------------------------------------------------------------------------------- |
| `beatrix::model` | `productName()`, `productVersion()`, `stepsPerPattern`, `Project::defaultTempo`; `Project` (tempo, channel count, channels, `Project::maxChannels`) and `Channel` (its `Pattern`, and the argument of `Instrument::update`) for `Engine` and `Instrument`; `MixerTrack` and `minGainDb` for `MixerTrackProcessor` |
| JUCE (through `beatrix::model` and `beatrix::juce`) | `juce::AudioBuffer` from `juce_audio_basics` in `Engine` and `Instrument`; `juce::String` and `jassert` from `juce_core`. `engine` has no JUCE link of its own: `beatrix::model` brings `beatrix::juce` with it, and all JUCE modules are compiled there once (`cmake/JuceModules.cmake`) |

Used by: `gui` (`beatrix_gui`), the `app` executable (`Main.cpp` sets the window title) and `beatrix_tests`.

## Threading and real-time rules

`Engine::render` and the `Instrument` methods `update`, `noteOn`, `noteOff` and `render` run on the audio thread. `Instrument::prepare` runs on the thread that calls `Engine::prepare` or `Engine::setInstrument`. The [Real-Time Rules](../architecture.md#real-time-rules) apply to all audio code.

- **Shared with the message thread:** only `play()`, `stop()`, `isPlaying()` and `playheadStep()` may be called while `render` runs. They use three atomics: `playing`, `restartRequested` and `playhead`. The clock, the open notes, the project and the instruments belong to the audio thread. `StepClock` is not thread-safe, so `stop()` does not reset it: it sets `restartRequested` and the next `render` does the reset.
- **Not safe during rendering:** `prepare`, `setProject` and `setInstrument` are plain setters. Call them only while no block is being rendered. Making them safe is #59.
- **No locks, allocations or I/O in `render`:** instruments, open notes and step events live in fixed arrays, and the project is read without copying. A `static_assert` checks that `std::atomic<bool>` and `std::atomic<int>` are lock-free. No test checks the rest; code review does.
- **At most 16 step events per block:** a block longer than 16 steps loses the starts beyond the 16th because `StepClock` drops them.
- **Tail after `stop()`:** the engine sends `noteOff` to the open notes and then calls the instrument no more until the next `play()`. An instrument that ignores `noteOff` (for example a one-shot sample) keeps its voice position and may finish its old tail after the next `play()`.
- **Playhead after a quick `stop()` and `play()`:** `playheadStep()` may show the previous step until the next block starts.

`StepClock::advance` does not lock, allocate or do I/O. `StepClock` itself is not thread-safe: `setTempo` and `advance` must be called from the same thread, which is the audio thread inside `Engine::render`.

## Tests

| Test file                            | Covers                                       |
| ------------------------------------ | -------------------------------------------- |
| `tests/unit/WindowTitleTests.cpp`    | Title contains the product name and version  |
| `tests/unit/StepClockTests.cpp`      | Step positions at 44.1 and 48 kHz, any block size, no drift, tempo changes, wrap, reset, defaults, full event buffer |
| `tests/unit/EngineRenderTests.cpp`   | `Engine` with fake instruments: silence while stopped, `play`/`stop`, block split at step starts, output added to a cleared buffer, `noteOn` on the step sample and not on inactive steps, tempo and sample rate, `noteOff` one step later and before the next `noteOn`, restart at the first step after `stop`, `noteOff` to open notes on `stop`, playhead, `update` once per block, `prepare` reaching every instrument, missing instruments and channels beyond the project, invalid channel index, replacing and removing instruments |
| `tests/unit/MixerTrackProcessorTests.cpp` | Gain law (0 dB, −6 dB, +6 dB, `minGainDb` is silence), range limits, 20 ms smoothing up and down across blocks, first block and `prepare` |
| `tests/unit/EngineMixTests.cpp`      | Channel volume, master volume applied to the sum, both together, channel buffers cleared every block, split blocks, only the rendered samples change, smoothing in the engine, defaults before `prepare` |
| `tests/unit/support/FakeInstrument.h` | Test double used by `EngineRenderTests.cpp`: records every `update`, `noteOn`, `noteOff` and `render` call with the sample position it happens at, and adds a constant level to both output channels |

Part of the 90% line and branch coverage gate and of mutation testing. The real-time rules of `Engine::render` are not covered by a test.

## Status and open issues

Implemented: window title, sample-accurate step clock (#30), instrument interface and engine render (#57), channel and master volume (#37). Planned:

- #32, #33, #58 – load samples and play them on active steps as one-shots
- #41, #42 – synth oscillator, envelope and filter
- #59 – lock-free project snapshots for the audio thread
- #38, #39 – pan, mute and solo
- #47 – export to WAV
