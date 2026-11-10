# ADR-0031: Default project, drum kit and background sample loading

- **Status:** Accepted
- **Date:** 2026-11-10
- **Issue:** #34

## Context

The app started with eight silent channels named `Channel 1` to `Channel 8`: `SampleLoader` ([ADR-0030](0030-sample-loader.md)) could read a file and `SamplerInstrument` ([ADR-0026](0026-sampler-instrument.md)) could play a buffer, but nothing connected `SamplerParams::samplePath` to either, and the repository shipped no samples. A user must be able to make a rhythm without their own samples, and loading a file must not block the message thread or touch the audio thread.

## Decision

- We will ship six one-shots (`kick`, `snare`, `closed-hat`, `open-hat`, `clap`, `perc`, 44.1 kHz, 16-bit mono WAV) in `assets/samples/`. They are synthesized by `scripts/generate-drum-kit.py` (fixed seed, so it reproduces them) and dedicated to the public domain under CC0 1.0 (`assets/samples/LICENSE.md`).
- A post-build step copies `assets/samples/` to `samples/` next to the `Beatrix` binary; `Main.cpp` finds the kit there through `juce::File::currentExecutableFile`, on Windows and Linux alike.
- `createDefaultProject(kitDirectory)` in `model` builds the mockup's channels: Kick, Snare, Closed hat, Open hat, Clap, Bass, Lead, Perc. The drum channels are samplers with the full path of their kit file; Bass and Lead are synths. The steps start off. `Main.cpp` replaces the document with it after the audio device has started, so the kit is loaded at the device rate.
- `AudioHost::setSample(channel, buffer)` keeps the buffer for the channel and, if it is a sampler, gives the engine a new `SamplerInstrument` that plays it (`Engine::setInstrument`, safe while playing). A sampler rebuilt later (type or channel-count change) gets the kept buffer again. `AudioHost::sampleRate()` is the rate of the last device start.
- `SampleManager` in `gui` listens to the document. When a channel's `samplePath` changes it loads the file with `SampleLoader` on a one-thread `juce::ThreadPool`, at `AudioHost::sampleRate()`, and an `AsyncUpdater` applies the result on the message thread. A result is used only while the path is still the channel's, so a quick change or a removed channel never gets an old sample. An empty path clears the sample at once. A failed load clears the sample and calls the handler set with `setLoadErrorHandler`, with the channel and the message; `MainComponent` writes it to `juce::Logger` until the GUI can show errors.
- `SampleManager::finishPendingLoads()` waits for the requested loads and applies them at once. The GUI tests use it, because they run without a message loop (`JUCE_MODAL_LOOPS_PERMITTED` is off).

## Alternatives Considered

- **Downloading a third-party CC0 pack** — real recordings sound better, but the licence and origin of every file would have to be checked and tracked; synthesized samples are ours and reproducible.
- **Embedding the kit with `juce_add_binary_data` like the fonts** — no files to copy, but `samplePath` is a file path that the instrument editor (#43) and saved projects (#45) use, so the kit has to be real files.
- **Loading on the message thread** — simpler and deterministic, but a large file would freeze the GUI.
- **Calling `SamplerInstrument::setSample` on the instrument the engine plays** — the audio thread reads the sample during `render`, so it would be a data race; a new instrument goes through the snapshot handoff ([ADR-0024](0024-realtime-snapshot-handoff.md)).

## Consequences

- Play in a new session is audible as soon as a drum step is on. The kit adds about 200 KB to the repository and to the build output.
- Samples are loaded at the rate of the device that was running when their path changed. A later device restart at another rate (for example from the settings dialog, #36) does not reload them, so they play at the wrong pitch until their path changes again; a follow-up must reload on a rate change.
- Swapping a sample cuts the note the channel is playing, because the channel gets a new instrument.
- Packaging or installing the app (outside the build tree) must also copy `samples/` next to the binary.
