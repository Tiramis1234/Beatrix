# ADR-0017: Sample-accurate step clock

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #30

## Context

The engine has to know on which sample each 1/16 step starts so that playback stays in time at any tempo, sample rate and block size ([architecture.md](../architecture.md#real-time-rules)). A step is `sampleRate * 60 / bpm / 4` samples long, which is usually fractional (5512.5 samples at 120 BPM and 44.1 kHz). The audio device decides the block size, so the same tempo must produce the same step positions whether the engine is called with 1, 512 or 4096 samples at a time. The clock runs on the audio thread, so it must not lock or allocate.

## Decision

- We will provide `beatrix::StepClock` in `engine`. `advance(numSamples, events)` writes a `StepEvent { sampleOffset, step }` for every step that starts inside the block and returns how many it wrote.
- We will keep the position in absolute terms: the number of samples since `reset()` as a 64-bit integer, and the exact start of the next step as a `double` computed as `segmentStart + n * stepLength`, where `segmentStart` is where the current tempo began and `n` counts the steps since then. Step positions are therefore independent of how the samples are split into blocks, and multiplying instead of adding one step length per step keeps the rounding error from accumulating.
- A step starts on the first sample at or after its exact start (`ceil`), so an event never fires before its time. Starts within 1e-6 of a whole sample count as that sample, so rounding noise on an exact boundary does not delay a step by one sample.
- The length of a step is computed when the step starts, so `setTempo` takes effect from the next step and never moves a step that is already scheduled.
- Steps wrap from 16 back to 1 (`stepsPerPattern` from `model`).
- If a block holds more step starts than `events` can take, the extra events are dropped while the clock keeps counting, instead of writing past the buffer. With the contract's 16 events this cannot happen for blocks shorter than 16 steps.

## Alternatives Considered

- **Sample counter relative to the current block** (subtract `numSamples` after every block) — simpler state, but the rounding error then depends on the block size, so different devices could place a step one sample apart.
- **Adding the step length to a `double` for every step** — the first version; after 300 s at 133.7 BPM and 48 kHz the sum reached `14400000.0000001` instead of `14400000`, and `ceil` placed that step one sample late.
- **Rounding each step length to whole samples** — trivial integer arithmetic, but the error accumulates: at 120 BPM and 44.1 kHz the pattern would drift by 8 samples per bar.
- **`round` or `floor` instead of `ceil`** — equally accurate, but they can fire an event up to one sample before its exact time.

## Consequences

- Instruments (#57) receive exact sample offsets within each block and do not need their own timing.
- `setTempo` is a plain setter; handing the tempo from the GUI to the audio thread is left to the project snapshot (#59).
- The 64-bit counter overflows only after millions of years of playback; the `double` step start keeps sub-sample precision for many hours.
