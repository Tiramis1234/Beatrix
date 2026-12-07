# ADR-0049: Synth envelope, filter and instrument reset

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #42

## Context

The synth of [ADR-0038](0038-synth-oscillator.md) plays a plain gate, so every note clicks at its start and end, and the attack, decay, sustain, release, cutoff and resonance that the instrument editor writes to `SynthParams` ([ADR-0037](0037-instrument-editor-and-channel-preview.md)) have no effect. #42 asks for an ADSR amplitude envelope, a low-pass state-variable filter with cutoff and resonance, and a retrigger that does not click. With a release, a note can outlive `stop()`: the engine sends `noteOff` and then calls the instrument no more ([ADR-0023](0023-instrument-interface.md)), so the tail would freeze and finish at the next `play()`. Everything runs on the audio thread, so nothing may lock, allocate or do I/O there.

## Decision

- We will add `virtual void reset() = 0` to `Instrument`: it silences the instrument, whatever it was playing. After `stop()` the engine sends `noteOff` to the open notes and then calls `reset()` on every instrument of the snapshot, also those beyond the project's channel count, so a channel added back later starts from silence. `SamplerInstrument::reset()` stops its voice. The contract was agreed on #57 for #58, which closed without it, and was taken over in #42.
- `SynthInstrument` shapes its tone with `juce::ADSR`, linear segments in milliseconds from `SynthParams`. `update` passes new parameters to the ADSR only when one of the four fields changed: `juce::ADSR::setParameters` recomputes a running release from the sustain level, so with sustain 0 it would cut a release that started during the attack or the decay.
- A `noteOn` while a note still sounds (the envelope is active and its last level is above 0) keeps that note as a second voice that fades out linearly from its last level over 5 ms, next to the new note, which starts at phase 0 with a fresh envelope. A second `noteOn` on the same sample (a preview and a step of the pattern) keeps the fade of the note that sounds. `reset()` drops both voices.
- The signal path of each voice is oscillator, then filter, then envelope, as in a classic subtractive synth. The filter is a `juce::dsp::StateVariableTPTFilter<double>` in low-pass mode. Each note starts its filter from silence; on a retrigger the two filters swap, so the fading voice keeps the state of its filter and does not click. `std::swap` moves the state buffers and does not allocate; `prepare` allocates them.
- The resonance maps exponentially to the Q of the filter, from 1/√2 (no boost at the cutoff) at 0 to 10 at 1: `Q = (1/√2) · (10 / (1/√2))^resonance`. The default 0.2 gives Q ≈ 1.2, about 1.6 dB at the cutoff.
- The highest cutoff the model allows, 20 kHz, opens the filter: the tone is not filtered at all. Below it the cutoff is held under 0.49 times the sample rate, the highest frequency the filter can represent.

## Alternatives Considered

- **Fading the old note into a short silence before the new one** — simpler, but the new note would start late, and the step would no longer start on its exact sample.
- **Restarting the envelope from its current level** — no second voice, but the new note would not start from phase 0 and a fresh attack, so steps would sound different depending on what was playing.
- **Filter after the envelope, one filter for the mix** — one filter less, but the filter would keep ringing after the envelope ends, so a note would not end in exact silence, and its state would carry into the next note.
- **Resetting the filter only on `reset()`** — the next note would start with the state the previous note left, so the same step would sound different.
- **Linear resonance from 1/√2 to 10** — the default 0.2 would give Q ≈ 2.6, an audible peak on every default synth.
- **Always filtering, even at 20 kHz** — no way to hear the plain oscillator, and the phase shift near the top would change the waveform.
- **A tail that finishes at the next `play()`** — what ADR-0023 allowed; with a release of up to 5 s it would be heard as a leftover of the last playback.

## Consequences

- The synth view of the instrument editor now changes the sound: envelope, cutoff and resonance apply from the next block.
- Every implementation of `Instrument` has to provide `reset()`; the test doubles record it.
- A synth tail stops at once on `stop()`, without a release; this is a cut, not a fade, as for the sampler.
- Each synth keeps two filters, and the oscillator of the fading voice runs for 5 ms after a retrigger.
- With a high resonance a new note rings at the cutoff for a few milliseconds while its filter settles; this is the sound of the filter, not a click.
- A cutoff change takes effect at the next block without smoothing, so fast automation could zipper; there is no automation yet.
- There is one fading voice. A third `noteOn` within the 5 ms of a fade (for example a preview at the start of a block and a step later in the same block) drops the fading note at once, which can click.
- Moving the cutoff across 20 kHz during a note switches between the plain tone and a filter that has not run, so the switch can step at the block boundary.
