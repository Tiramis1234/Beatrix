# ADR-0023: Instrument interface and the engine

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #57

## Context

The sampler (#58) and the synth (#41) are built in parallel, and the mixer (#37–#39) and the audio host (#60) sit on top of the engine, so they all need one interface to code against. `StepClock` ([ADR-0017](0017-sample-accurate-step-clock.md)) says on which sample of a block each step starts; the engine has to join that with the pattern, start the instruments on those samples and mix their output. The engine runs on the audio thread, while `play`, `stop` and the playhead belong to the message thread ([Real-Time Rules](../architecture.md#real-time-rules)).

## Decision

- We will define `beatrix::Instrument` in `engine` with `prepare`, `update(const Channel&)`, `noteOn`, `noteOff` and `render(buffer, startSample, numSamples)`. `render` adds its stereo output to the buffer instead of replacing it, so the engine mixes by summing and instruments know nothing about each other.
- `Engine::render(buffer, numSamples)` clears the first `numSamples` samples, then splits the block at the `StepClock` events: it renders every instrument up to the step start, starts the step, and goes on. No empty segment is rendered, so `noteOn` always means "from the next rendered sample" and a note starts on the exact sample of its step.
- `update` is called once per block for every instrument, with its channel of the current project, before any `noteOn`. The project tempo goes to the clock at the same moment, so it takes effect from the next step ([ADR-0017](0017-sample-accurate-step-clock.md)).
- The gate of a note lasts one step. `noteOff` comes at the next step boundary even if that step is off, and before the `noteOn` of the same sample when two active steps follow each other.
- Only three atomics are shared with the message thread: `playing`, `restartRequested` and `playhead`. The clock, the gates, the project and the instruments belong to the audio thread. `play()` sets the playhead to 0 and `playing` (nothing happens while playing). `stop()` clears `playing` and sets `restartRequested` (stopping a stopped engine has no visible effect, because the clock is already reset). The next `render()` handles the restart on the audio thread: it sends `noteOff` to the open gates and resets the clock, so the next `play()` starts at step 1. `StepClock` is not thread-safe, so `play()` and `stop()` never touch it. While stopped, `render()` only clears the buffer.
- `playheadStep()` is −1 while stopped, 0 right after `play()`, and then the step that started last.
- `render()` does not lock, allocate or do I/O: instruments, gates and step events live in fixed arrays, it reads the project without copying it, and the atomics are checked to be lock-free with a `static_assert`. There is no test for this: an allocation counter or a multithreaded test would be flaky or tied to one platform, so it is guarded by the `static_assert`, code review and this record.
- `numSamples` must not exceed the `maximumBlockSize` given to `prepare` (a debug assertion checks it). The engine takes at most 16 step starts per block; `StepClock` drops the rest, which cannot happen for realistic block sizes.
- Channels without an instrument stay silent, and instruments of channels beyond the project's channel count are ignored. `setInstrument` ignores an invalid channel index (and destroys the instrument) with a debug assertion, and prepares a valid instrument right away.
- `prepare`, `setProject` and `setInstrument` are plain setters here. They are not safe while `render()` runs until #59 hands snapshots to the audio thread.

## Alternatives Considered

- **MIDI-style events inside the audio buffer** — a familiar model, but every instrument would have to parse events and split its own blocks. Calling `noteOn` between two `render` calls keeps the interface small.
- **One `render` call per block with a list of events** — fewer calls, but the sampler and the synth would each repeat the timing code. Splitting in the engine keeps it in one place, where a fake instrument can test it.
- **Resetting the clock from the message thread under a mutex** — the audio thread would have to wait for the lock, and `StepClock` is not thread-safe anyway. The restart flag moves the reset onto the audio thread without a lock.
- **`Instrument::reset()` to silence the voices on stop** — it would fix the tail described below, but it changes the contract agreed on the issue, which the issues waiting for this one rely on. It needs a separate, agreed change.

## Consequences

- After `stop()` the engine sends `noteOff` and then calls the instrument no more until the next `play()`. An instrument that ignores `noteOff` (the one-shot sampler of #58) keeps its voice position and may finish its old tail after the next `play()`.
- `prepare`, `setProject` and `setInstrument` must not be called while a block is rendered until #59 lands; only `play`, `stop`, `isPlaying` and `playheadStep` may be.
- After a quick `stop()` and `play()` the playhead may show the previous step until the next block starts, which is at most one block.
- The tests run without an audio device: `FakeInstrument` records the calls with their sample positions.
- The real-time rules for `render()` are not enforced by a test; a change that allocates or locks in `render()` has to be caught in review.
