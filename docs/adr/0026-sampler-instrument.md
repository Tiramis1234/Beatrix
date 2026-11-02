# ADR-0026: One-shot sampler instrument and the instrument factory

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #58

## Context

A sampler channel has to play its sample on every active step. The `Instrument` interface and the `Engine` exist ([ADR-0023](0023-instrument-interface.md)), but there is no concrete instrument yet, and the code that will build the engine's instruments from a project (the audio host, #60) needs one place that maps a channel to an instrument. Loading sample files (#32) is built in parallel, so the sampler has to work on a buffer it is given.

## Decision

- We will add `beatrix::SamplerInstrument` in `engine`. It has one voice and plays a sample once per `noteOn`: a `noteOn` starts at the first sample and cuts the voice that is playing, `noteOff` is ignored, and the voice ends by itself at the end of the sample.
- `render` adds the sample to output channels 0 and 1, scaled by the gain. A mono sample is played on both channels, and an instrument without a sample (or with a buffer that has no channels) is silent.
- `update` converts `SamplerParams::gainDb` with `juce::Decibels::decibelsToGain(gainDb, minGainDb)`, so `minGainDb` is silence and not −60 dB.
- The sample is a `std::shared_ptr<const juce::AudioBuffer<float>>` that is already at the engine sample rate, given with `setSample` before playback. The instrument does no file I/O, resampling or pitch change. `setSample` also stops the voice.
- We will add `createInstrument(const Channel&)`, which returns a new `SamplerInstrument` for a sampler channel and `nullptr` for a synth channel until the synth (#41) exists. It does not load the sample.

## Alternatives Considered

- **Letting `noteOff` stop the voice** — the sound would be cut after one step, but a drum hit should ring out, and the issue asks for a one-shot.
- **Several voices per channel** — retriggers could overlap, but a sampler channel is one row of the sequencer and the issue asks for one voice that is cut.
- **Adding `Instrument::reset()` to cut the tail after `stop()`** — it changes the contract of [ADR-0023](0023-instrument-interface.md) that the issues waiting for it rely on, so it needs a separate, agreed change.
- **Loading the file inside `createInstrument`** — it would add file I/O to the factory and depend on #32. The caller will give the buffer with `setSample`.

## Consequences

- After `stop()` the engine calls the sampler no more until the next `play()`, and `noteOff` does not stop it, so a sample that was still playing at `stop()` can finish its tail after the next `play()` unless a `noteOn` cuts it first. This is the limitation described in [ADR-0023](0023-instrument-interface.md).
- `setSample` changes data that `render` reads, so it must not be called while a block is rendered. To swap a sample during playback, give the engine a new instrument with `Engine::setInstrument`, which is safe since [ADR-0024](0024-realtime-snapshot-handoff.md); keeping the sample in a `RealtimeSnapshot` inside the instrument is a follow-up.
- The factory test for synth channels (`nullptr`) has to change when #41 adds the synth.
- The mixer settings of the channel (volume, and later pan, mute and solo) are not applied here; the engine applies them to the output of the instrument ([ADR-0025](0025-track-and-master-volume.md)).