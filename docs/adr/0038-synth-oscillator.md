# ADR-0038: Synth oscillator

- **Status:** Accepted
- **Date:** 2026-11-24
- **Issue:** #41

## Context

A synth channel has to play a tone instead of a sample. The channel already stores its `SynthParams` ([ADR-0020](0020-channel-instruments-and-naming.md)), but `createInstrument` returned `nullptr` for it, so the engine kept it silent ([ADR-0026](0026-sampler-instrument.md)). The envelope and the filter come later (#42); until then the amplitude is a plain gate. The oscillator runs on the audio thread, so it must not lock, allocate or do I/O.

## Decision

- We will add `beatrix::SynthInstrument` in `engine`, with only the `Instrument` methods. It is monophonic: one phase accumulator, read with the waveform of `SynthParams::waveform`.
- The pitch is equal tempered with A4 = MIDI 69 = 440 Hz, so the default note 48 (C3) is 130.81 Hz. The phase advance per sample is that frequency divided by the sample rate from `prepare` (44.1 kHz before `prepare`).
- Saw (`2φ − 1`) and square (±1) are band-limited with a two-sample polyBLEP at each jump. Sine and triangle are generated directly: they have no jump, and the issue asks for anti-aliasing on saw and square only.
- `noteOn` opens the gate and restarts the phase at 0, so every step sounds the same; `noteOff` closes it. While the gate is closed `render` adds nothing. Every waveform starts at 0: for saw and square, polyBLEP puts the first sample in the middle of the jump at phase 0.
- At 0 dB the peak is ±1.0, like a sample played unchanged. `update` converts `SynthParams::gainDb` with `decibelsToGain(gainDb, minGainDb)`, so `minGainDb` is silence. The same signal goes to output channels 0 and 1.
- `update` takes the waveform, the note and the gain once per block; a change takes effect from the next block and the phase goes on.
- `createInstrument` returns a `SynthInstrument` for a synth channel.

## Alternatives Considered

- **A free-running phase** — notes would start at a different point of the cycle every time, so steps would sound slightly different and tests would depend on what was played before.
- **Anti-aliasing the triangle as well (polyBLAMP)** — better at high notes, but outside the issue's scope and more code to test; the triangle has no jump, so its aliasing is much weaker than that of a saw.
- **Headroom below full scale (for example ±0.5)** — fewer clips when the synth plays on top of drums, but the sampler plays samples at full level, and the gain and the mixer volume already set the level.
- **`juce::dsp::Oscillator`** — it has no band-limiting, so saw and square would alias.
- **Adding `Instrument::reset()`** — proposed on #57 for #58, but it is not on `main` and it changes the contract of [ADR-0023](0023-instrument-interface.md). With a plain gate it is not needed: the `noteOff` that the engine sends on `stop()` silences the tone at once.

## Consequences

- Synth channels make sound in the app: the audio host builds their instruments with `createInstrument`.
- The gate switches the tone on and off at full level, so notes click at their start and end until the envelope of #42 shapes them.
- #42 adds the envelope and the filter to this class. A release tail that is still running at `stop()` is frozen until the next `play()` ([ADR-0023](0023-instrument-interface.md)); #42 has to handle it, either with a new `noteOn` restarting the envelope or with an agreed `Instrument::reset()`.
- A pitch or waveform change in the middle of a note takes effect at the next block, not at the exact sample.
