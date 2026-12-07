# ADR-0050: Per-track effect chain slot

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #119

## Context

The MVP has no effects, but the architecture promises that post-MVP effects (EQ, reverb, delay, ...) can be added without rewriting the mixer path. Each channel and the master already go through a `MixerTrackProcessor` (volume, constant-power pan; ADR-0025, ADR-0035), which runs on the audio thread. The issue fixes the contract of `Effect` and `EffectChain`; an effect needs the maximum block size in `prepare`, which `MixerTrackProcessor::prepare(sampleRate)` did not receive.

## Decision

We will add an abstract `Effect` (`prepare(sampleRate, maxBlockSize)`, `process(buffer, startSample, numSamples)`) and an `EffectChain` that owns its effects in a `std::vector<std::unique_ptr<Effect>>` and runs them in the order they were added.

- Every `MixerTrackProcessor` owns one `EffectChain`, reachable through `effects()`. The master processor has one too, empty like the others.
- `MixerTrackProcessor::process` runs the chain first, on the same sample range, and only then applies the volume and the pan. A volume or pan change therefore never alters what an effect hears, which is how a channel strip in a DAW behaves (insert effects pre-fader).
- `MixerTrackProcessor::prepare` becomes `prepare(sampleRate, maximumBlockSize)` and prepares the chain; `Engine` passes the block size it already has. `reset()` leaves the effects alone: the `Effect` contract has no reset yet.
- Effects are added only on the message thread before `prepare`, so `process` iterates a vector that does not change and does not lock or allocate. An empty chain does nothing, so a track without effects is bit-identical to the mixer before this change.
- The engine does not yet expose a way to put effects on a track; that comes with the first real effect.

## Alternatives Considered

- **A second `MixerTrackProcessor::prepare` overload or a default block size** — keeps the old call sites, but an effect prepared with a guessed block size could overrun its buffers; there are only two callers, both in `Engine`.
- **Chain after volume and pan (post-fader)** — makes the effect input depend on the fader, so reverb or compression would change character with the volume; the issue asks for the chain before volume and pan.
- **The chain in `Engine` next to the processors** — keeps `MixerTrackProcessor` unchanged, but splits one track's processing over two places and the master would need its own special case.
- **A lock-free list that can change while playing** — needed only once effects are edited live; not worth the complexity while every chain is empty.

## Consequences

- Post-MVP effects implement `Effect` and are added to `MixerTrackProcessor::effects()` without changing the mixing code.
- Adding or removing effects while audio runs is not safe yet: it needs a handoff to the audio thread (for example through `RealtimeSnapshot`) when live effect editing is added.
- `Effect` has no `reset`, so effect tails (a reverb) survive a `stop()`; add it together with the first effect that has a tail.
- No test checks that `process` makes no allocations; it relies on the code shape until #120 adds an allocation check on the audio thread.
