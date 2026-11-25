# ADR-0037: Instrument editor and channel preview

- **Status:** Accepted
- **Date:** 2026-11-24
- **Issue:** #43

## Context

A user has to be able to open a channel and edit its sound: the sample and its gain for a sampler channel, or the synth parameters for a synth channel, and hear the result without playing the pattern. The model already holds every parameter (`SamplerParams`, `SynthParams`, #55), `SampleManager` loads a sample whenever `samplePath` changes (#34), and the GUI controls playback through the `Transport` interface (ADR-0019). The issue fixes the editor's constructor, `InstrumentEditor(ProjectDocument&, int channelIndex, Transport& preview)`, and adds `Engine::previewChannel(int)`: one note outside the pattern, called on the message thread without locks.

The engine renders nothing while stopped, and the instruments only learn when a note ends from `noteOff`. A preview therefore needs a rule for how long its note lasts and for what is rendered while the pattern is not running.

## Decision

We will build the editor from three components: `InstrumentEditor` (the channel's name and a Sampler / Synth switch) shows either `SamplerEditor` or `SynthEditor`. Each writes through `ProjectDocument::modify` and listens to the document, like the mixer strips (ADR-0027). The sampler view only writes `samplePath`; it reads the file again for its waveform and format line (`SampleOverview`), at the file's own sample rate, because the engine's copy is resampled and lives on the audio side. The file dialog and the file reading are injected (`setFileChooser`, a `StreamOpener`), so the GUI tests use files in memory. Clicking the `SMP` / `SYN` tag in the rack opens one window per channel in `MainComponent`.

`Transport` gets `previewChannel(int)`, which `EngineTransport` forwards to `Engine::previewChannel`. The engine takes preview requests as one bit per channel in an atomic, read with a single exchange at the start of each block. A preview note lasts one step at the project tempo (`StepClock::samplesPerStep`), the same gate a step of the pattern gets, and `noteOff` comes on that exact sample. While stopped, only the previewed channels are updated, rendered and mixed, and they keep rendering after the gate until `stop()` or `play()`, so a release or a one-shot tail is heard. While playing, the preview note starts at the next block and the next step closes it.

## Alternatives Considered

- **A separate preview voice in the GUI** (play the file or a synth directly from the editor) — it would not sound like the channel in the mix, and the synth exists only in the engine.
- **Starting the engine for a preview** — it would move the playhead and start the pattern, which the user did not ask for.
- **Rendering every channel while stopped** — tails of notes cut by `stop()` would play on, which changes how stop behaves today (ADR-0023).
- **A fixed preview length in milliseconds** — the step gate is what the pattern plays, so the preview sounds like the channel does in the song.

## Consequences

- The synth view edits the envelope, cutoff and resonance, which the synth oscillator (ADR-0038) does not apply yet; a synth preview plays its waveform, note and gain.
- A previewed channel stays in the stopped render until `stop()` or `play()`, which costs one channel of rendering while it is silent.
- `Transport` implementations, including test doubles, must implement `previewChannel`.
- Editors are indexed by channel. After a channel is removed, an open editor shows the channel that took its index, and one past the last channel ignores its controls.
- The sample file is read twice: by `SampleManager` for the engine and by `SampleOverview` for the waveform, on the message thread. Drum samples are small; long files would block the GUI briefly.
