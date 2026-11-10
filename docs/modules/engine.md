# Module: `engine`

- **CMake target:** `engine`, alias `beatrix::engine` (`src/engine/CMakeLists.txt`)
- **Namespace / include path:** `beatrix`, `beatrix/engine/...`

## Purpose

Turns the [`model`](model.md) into sound. Today it holds the sample-accurate step clock, the `Instrument` interface, the `Engine` that starts the instruments on the active steps of a project and mixes their output into a buffer, the lock-free snapshot handoff from the message thread (`RealtimeSnapshot`, `EngineBridge`), and the window title helper. It applies the volume of each channel and of the master. The only concrete instrument is the one-shot `SamplerInstrument`, created by `createInstrument`; `SampleLoader` reads WAV, AIFF and FLAC files into buffers for it. The app plays that engine through the audio device ([ADR-0028](../adr/0028-audio-host.md)). Nothing calls the loader yet (#34), and there is no pan, mute or solo and no WAV render yet (see [architecture.md](../architecture.md#modules) and [Status and open issues](#status-and-open-issues)).

## Public API

| Type / function            | Header                                           | Does                                                              |
| -------------------------- | ------------------------------------------------ | ----------------------------------------------------------------- |
| `beatrix::windowTitle()`   | `src/engine/include/beatrix/engine/WindowTitle.h` | Returns `productName() + " " + productVersion()`, e.g. `Beatrix 0.1.0` |
| `beatrix::StepClock`, `beatrix::StepEvent` | `src/engine/include/beatrix/engine/StepClock.h` | `prepare(sampleRate)`, `setTempo(bpm)`, `reset()`; `advance(numSamples, events)` writes a `StepEvent { sampleOffset, step }` for every 1/16 step that starts in the block and returns how many |
| `beatrix::Instrument`      | `src/engine/include/beatrix/engine/Instrument.h` | Abstract sound source of one channel: `prepare(sampleRate, maximumBlockSize)`, `update(const Channel&)`, `noteOn()`, `noteOff()`, `render(buffer, startSample, numSamples)` |
| `beatrix::MixerTrackProcessor` | `src/engine/include/beatrix/engine/MixerTrackProcessor.h` | `prepare(sampleRate)`; `process(buffer, startSample, numSamples, track)` multiplies a stereo range in place by the gain of `track.volumeDb` (`minGainDb` is silence, up to +6 dB), smoothed over 20 ms |
| `beatrix::Engine`          | `src/engine/include/beatrix/engine/Engine.h`     | `prepare(sampleRate, maximumBlockSize)`, `setProject(project)`, `setInstrument(channelIndex, instrument)`, `play()`, `stop()`, `isPlaying()`, `playheadStep()`, `render(buffer, numSamples)` |
| `beatrix::RealtimeSnapshot<T>` | `src/engine/include/beatrix/engine/RealtimeSnapshot.h` | Triple buffer: `publish(value)` on one writer thread, `read()` on one reader thread returns the newest value wait-free |
| `beatrix::EngineBridge`    | `src/engine/include/beatrix/engine/EngineBridge.h` | `EngineBridge(ProjectDocument&, Engine&)`: a `ProjectDocument::Listener` that calls `Engine::setProject` with the current project and then with every change |
| `beatrix::SamplerInstrument` | `src/engine/include/beatrix/engine/SamplerInstrument.h` | An `Instrument` that plays a sample once per `noteOn`: `setSample(std::shared_ptr<const juce::AudioBuffer<float>>)` plus the `Instrument` methods |
| `beatrix::SampleLoader`, `beatrix::SampleLoadResult`, `beatrix::StreamOpener` | `src/engine/include/beatrix/engine/SampleLoader.h` | `SampleLoader(StreamOpener)`; `load(path, targetSampleRate)` returns `{ audio, error }`: the audio at the target rate, or a null buffer and an error message |
| `beatrix::createInstrument()` | `src/engine/include/beatrix/engine/InstrumentFactory.h` | `createInstrument(const Channel&)` returns a new `SamplerInstrument` for a sampler channel and `nullptr` for a synth channel (the synth is #41) |

`StepClock` places step 0 at sample 0 after `reset()` (also called by `prepare`). A step is `sampleRate * 60 / bpm / 4` samples long and starts on the first sample at or after its exact start, e.g. 0, 5513, 11025 at 120 BPM and 44.1 kHz. Positions are the same for any block size and do not drift; `setTempo` takes effect from the next step; steps wrap from 15 to 0. Before `prepare` and `setTempo` it runs at 44.1 kHz and `Project::defaultTempo`. Events that do not fit `events` are dropped while the clock keeps counting. See [ADR-0017](../adr/0017-sample-accurate-step-clock.md).

`Engine::render` clears the first `numSamples` samples of the buffer, then writes the mix to its channels 0 and 1. While stopped it only clears. While playing it hands the project tempo to the `StepClock` and calls `update` on every instrument, once per block and before any note. It splits the block at the step starts: it renders every instrument up to the step, then closes the open notes and starts those of the channels whose step is on, so a note starts on the exact sample of its step and no empty segment is rendered. A note lasts one step: `noteOff` comes at the next step start even if that step is off, and before the `noteOn` of the same sample when two active steps follow each other. A channel without an instrument stays silent, and instruments of channels beyond the project's channel count are ignored. `Instrument::render` adds to its buffer and never replaces it, so instruments know nothing about each other.

**Mixing:** every channel with an instrument renders into its own preallocated stereo buffer (sized in `prepare`, and in the constructor for the defaults); all channel buffers are cleared at the start of a playing block. At the end of the block the engine applies the `MixerTrackProcessor` of the channel with `Channel::mixer()`, adds the result to the output, and applies the master processor with `Project::master()` to the sum last. The track settings come from the project of the snapshot that the block renders with, so a volume change published with `setProject` takes effect at the next block, smoothed. The gain is `decibelsToGain(volumeDb, minGainDb)` and follows the volume in a 20 ms linear ramp, so a change makes no click; the first block after `prepare` takes the volume at once. See [ADR-0025](../adr/0025-track-and-master-volume.md).

`play()` starts at the first step and does nothing while playing. `stop()` ends playback; the next `render` sends `noteOff` to the notes that are still open and resets the clock, so the next `play()` starts at the first step again. Stopping a stopped engine has no visible effect. `playheadStep()` returns -1 while stopped, 0 right after `play()`, and then the step (0 to 15) that started last. `setInstrument` takes over the instrument, prepares it right away and replaces the one on that channel: once the audio thread has taken the new one, the old one gets no more calls (no `noteOff`) and is destroyed on the message thread by the next `setProject` or `setInstrument`; `nullptr` removes it, and an index outside `0` to `Project::maxChannels - 1` is ignored and the instrument is destroyed (debug builds assert). Before `prepare` the engine assumes 44.1 kHz and blocks of 512 samples. `numSamples` must not exceed the maximum block size given to `prepare` or the size of the buffer, and the buffer needs at least two channels; debug builds assert this. See [ADR-0023](../adr/0023-instrument-interface.md).

`RealtimeSnapshot<T>` holds three slots of `T`. Before the first `publish` the reader sees `T{}`. `publish` copies the value into the writer's slot, swaps it with the middle slot and frees the value it gets back (one the reader has left or never took). `read` takes the middle slot only when it holds a newer value, so the reference it returns stays the same until a later `read`; values the reader never saw are skipped. See [ADR-0024](../adr/0024-realtime-snapshot-handoff.md).

`SamplerInstrument` has one voice. `noteOn` starts the sample from its first frame and cuts the voice that was playing; `noteOff` is ignored, so the sample always plays to its end and then stops. `update` takes `SamplerParams::gainDb` from the channel (`minGainDb` is silence, not -60 dB) and `render` adds the sample, scaled by that gain, to both output channels; a mono sample is played on both. Without a sample (or with a buffer that has no channels) it is silent. The sample must already be at the engine sample rate: there is no resampling or pitch. `setSample` stops the voice and must not be called while a block is rendered. To swap a sample during playback, give the engine a new instrument with `setInstrument`, which is safe since #59; swapping the sample inside one instrument with a `RealtimeSnapshot` is a follow-up. `createInstrument` does not load a file, so `Channel::sampler().samplePath` is not used yet (#34). See [ADR-0026](../adr/0026-sampler-instrument.md).

`SampleLoader::load` opens the path through the injected `StreamOpener` and reads WAV, AIFF or FLAC (only these formats are registered). Mono stays mono, and a file with more than two channels keeps its first two. A file at another sample rate is resampled with `juce::LagrangeInterpolator` to `round(length * target / source)` frames; a file at the target rate is copied as it is. A stream that cannot be opened gives `Cannot open <path>`, data no reader accepts gives `<path> is not a supported audio file (WAV, AIFF or FLAC)`; in both cases `audio` is null. Loading allocates, so it must not run on the audio thread. See [ADR-0030](../adr/0030-sample-loader.md).

## Dependencies

| Depends on       | Why                                                                                   |
| ---------------- | ------------------------------------------------------------------------------------- |
| `beatrix::model` | `productName()`, `productVersion()`, `stepsPerPattern`, `Project::defaultTempo`; `Project` (tempo, channel count, channels, `Project::maxChannels`) and `Channel` (its `Pattern`, and the argument of `Instrument::update`) for `Engine` and `Instrument`; `MixerTrack` and `minGainDb` for `MixerTrackProcessor`; `ProjectDocument` for `EngineBridge` |
| JUCE (through `beatrix::model` and `beatrix::juce`) | `juce::AudioBuffer` from `juce_audio_basics` in `Engine` and `Instrument`, and `juce::LagrangeInterpolator` in `SampleLoader`; the WAV, AIFF and FLAC readers of `juce_audio_formats` in `SampleLoader`; `juce::String`, `juce::InputStream` and `jassert` from `juce_core`. `engine` has no JUCE link of its own: `beatrix::model` brings `beatrix::juce` with it, and all JUCE modules are compiled there once (`cmake/JuceModules.cmake`) |

Used by: `gui` (`beatrix_gui`, including `AudioHost` and `EngineTransport`), the `app` executable (`Main.cpp` sets the window title) and `beatrix_tests` / `beatrix_e2e_tests`.

## Threading and real-time rules

`Engine::render` and the `Instrument` methods `update`, `noteOn`, `noteOff` and `render` run on the audio thread. `Instrument::prepare` runs on the thread that calls `Engine::prepare` or `Engine::setInstrument`. `setProject`, `setInstrument` and `EngineBridge` run on the message thread. The [Real-Time Rules](../architecture.md#real-time-rules) apply to all audio code.

- **Shared with the message thread:** `play()`, `stop()`, `isPlaying()` and `playheadStep()` use three atomics: `playing`, `restartRequested` and `playhead`. The project and the instruments reach the audio thread as one `RealtimeSnapshot` that `setProject` and `setInstrument` publish and `render` reads at the start of each block. The clock and the open notes belong to the audio thread. `StepClock` is not thread-safe, so `stop()` does not reset it: it sets `restartRequested` and the next `render` does the reset.
- **Not safe during rendering:** only `prepare`; the audio device calls it while no block is being rendered. It also allocates the channel buffers and resets the mixer processors, whose smoothing state belongs to the audio thread.
- **No locks, allocations, frees or I/O in `render`:** open notes, step events, the mixer processors and the channel buffers (allocated in `prepare`) live in fixed arrays, and the snapshot is read without copying. The audio thread never copies or destroys the `shared_ptr`s of the instruments, so a replaced instrument is freed on the message thread. `static_assert`s check that `std::atomic<bool>`, `std::atomic<int>` and the snapshot's `std::atomic<std::uint8_t>` are lock-free. `RealtimeSnapshotTests.cpp` checks that `read()` does not allocate or free, and `EngineBridgeTests.cpp` that a replaced instrument is destroyed on the message thread; code review checks the rest.
- **At most 16 step events per block:** a block longer than 16 steps loses the starts beyond the 16th because `StepClock` drops them.
- **Tail after `stop()`:** the engine sends `noteOff` to the open notes and then calls the instrument no more until the next `play()`. An instrument that ignores `noteOff` (for example a one-shot sample) keeps its voice position and may finish its old tail after the next `play()`. `SamplerInstrument` does this: only a new `noteOn` cuts the tail.
- **Sample loading:** `SampleLoader::load` reads a file and allocates, so it runs off the audio thread; the buffer reaches the sampler through `setSample` before the instrument is handed to the engine.
- **Playhead after a quick `stop()` and `play()`:** `playheadStep()` may show the previous step until the next block starts.

`StepClock::advance` does not lock, allocate or do I/O. `StepClock` itself is not thread-safe: `setTempo` and `advance` must be called from the same thread, which is the audio thread inside `Engine::render`.

## Tests

| Test file                            | Covers                                       |
| ------------------------------------ | -------------------------------------------- |
| `tests/unit/WindowTitleTests.cpp`    | Title contains the product name and version  |
| `tests/unit/StepClockTests.cpp`      | Step positions at 44.1 and 48 kHz, any block size, no drift, tempo changes, wrap, reset, defaults, full event buffer |
| `tests/unit/EngineRenderTests.cpp`   | `Engine` with fake instruments: silence while stopped, `play`/`stop`, block split at step starts, output added to a cleared buffer, `noteOn` on the step sample and not on inactive steps, tempo and sample rate, `noteOff` one step later and before the next `noteOn`, restart at the first step after `stop`, `noteOff` to open notes on `stop`, playhead, `update` once per block, `prepare` reaching every instrument, missing instruments and channels beyond the project, invalid channel index, replacing and removing instruments |
| `tests/unit/RealtimeSnapshotTests.cpp` | Initial value, newest value, the reader's value kept until the next `read`, `read` without allocations, old values freed by the next `publish` |
| `tests/unit/EngineBridgeTests.cpp`   | `EngineBridge` publishes the current project and every change, and stops when destroyed; an instrument replaced during playback is destroyed on the message thread, not while the audio thread may use it |
| `tests/unit/MixerTrackProcessorTests.cpp` | Gain law (0 dB, −6 dB, +6 dB, `minGainDb` is silence), range limits, 20 ms smoothing up and down across blocks, first block and `prepare` |
| `tests/unit/EngineMixTests.cpp`      | Channel volume, master volume applied to the sum, both together, channel buffers cleared every block, split blocks, only the rendered samples change, smoothing in the engine, a channel without an instrument keeps its last gain, defaults before `prepare` |
| `tests/unit/SamplerInstrumentTests.cpp` | `SamplerInstrument` on synthetic buffers: silence before the first note, playback from the first sample, adding into the given range, reaching the end across blocks, retrigger cutting the voice, `noteOff` ignored, gain (including `minGainDb`), mono on both channels, no sample, a sample without channels, an empty sample, replacing the sample |
| `tests/unit/SampleLoaderTests.cpp`  | `SampleLoader` on files encoded in memory: WAV, AIFF and FLAC, mono kept mono, first two channels of a multichannel file, resampling (length, rounding, shape), no resampling at the same rate, missing and unreadable files |
| `tests/unit/InstrumentFactoryTests.cpp` | `createInstrument`: a sampler for sampler channels, a new instrument on every call, `nullptr` for synth channels |
| `tests/unit/support/FakeInstrument.h` | Test double used by `EngineRenderTests.cpp`, `EngineMixTests.cpp` and `EngineBridgeTests.cpp`: records every `update`, `noteOn`, `noteOff` and `render` call with the sample position it happens at, and adds a constant level to both output channels |

Part of the 90% line and branch coverage gate and of mutation testing. Beyond the allocation and thread checks above, the real-time rules of `Engine::render` are not covered by a test.

## Status and open issues

Implemented: window title, sample-accurate step clock (#30), instrument interface and engine render (#57), lock-free snapshots for the audio thread (#59), channel and master volume (#37), one-shot sampler instrument and `createInstrument` (#58), loading sample files (#32). The app plays the engine through the audio device (#60). Planned:

- #34 – load the shipped drum kit into the sampler
- #41, #42 – synth oscillator, envelope and filter
- #38, #39 – pan, mute and solo
- #47 – export to WAV
