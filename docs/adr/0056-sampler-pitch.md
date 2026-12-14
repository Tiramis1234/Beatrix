# ADR-0056: Sampler pitch by resampling on playback

- **Status:** Accepted
- **Date:** 2026-12-14
- **Issue:** #179

## Context

The MVP sampler has a pitch of ±24 semitones ([architecture](../architecture.md#instruments), mockup in [docs/ui](../ui/README.md)), but the model, the `.btx` file and `SamplerInstrument` had none: the sampler played its buffer frame by frame at the engine rate ([ADR-0026](0026-sampler-instrument.md)). The pitch has to change while a project plays, without allocation on the audio thread ([ADR-0052](0052-realtime-allocation-tests.md)), and older project files must keep loading. #172 is about to move `.btx` to format version 2.

## Decision

- `SamplerParams::pitchSemitones` is a float from `minPitchSemitones` (−24) to `maxPitchSemitones` (+24), default 0, clamped by `clamped()` like the other parameters.
- `.btx` stores it in each channel's `sampler` object as `"pitch"`. A sampler without the key loads 0, so files saved before #179 stay valid and the format version stays 1; a value of the wrong type is rejected like any other. The key is agreed with #172 for version 2.
- `SamplerInstrument::update` turns the pitch into a playback rate of 2^(semitones / 12) sample frames per output frame. `render` keeps the position as a `double`, reads the two frames around it and interpolates linearly; past the last frame the next one counts as silence, so the voice ends with a short fade instead of a hold. The note ends once the position passes the end, so +12 halves and −12 doubles its length. Only arithmetic runs per frame, nothing is allocated.
- One loop serves every pitch, 0 included: at a rate of 1 the fraction is always 0 and the output is the sample itself, so unpitched playback sounds exactly as before.
- A pitch change during a note takes effect at the next block and keeps the position.
- The sampler editor has a Pitch card right of Gain; the bottom row is split into two halves with a 12 px gap. Its slider moves in whole semitones and shows `+3 st`, `0 st` or `-12 st`. A fraction from a file is kept in the model and played, but the card shows it rounded.

## Alternatives Considered

- **Resample the buffer on load or on every pitch change** — every change would mean a new buffer and a reload off the audio thread, a change would not be heard at once, and the loaded buffer would no longer be the sample at the engine rate.
- **Higher-order (cubic, windowed sinc) interpolation or `juce::LagrangeInterpolator`** — better at high pitches, where linear interpolation aliases, but more code and state per channel for an MVP drum sampler. It can replace the inner loop later without changing the model or the file.
- **A separate rate-1 path with `addFrom`** — faster, but it gives the same output, so a mutant that removed the condition would survive.
- **Whole semitones in the model (`int`)** — simpler text, but it rules out fine tuning later and a file format change to get it.
- **Bumping `.btx` to version 2 here** — #172 owns that bump; an optional key needs none.

## Consequences

- Each channel can be tuned up or down two octaves; projects keep the pitch.
- An older Beatrix ignores `"pitch"` and plays the sample unpitched.
- At large positive pitches linear interpolation aliases audibly; a better interpolator is a possible follow-up.
- The editor cannot set a fraction of a semitone yet; a fine-tune control would need only a GUI change.
