# ADR-0024: Realtime snapshot handoff

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #59

## Context

The GUI edits the project on the message thread through `ProjectDocument`, while `Engine::render` reads the project and the instruments on the audio thread. Until now `Engine::setProject` and `Engine::setInstrument` were plain setters that could only be called while no block was rendered ([ADR-0023](0023-instrument-interface.md)). The [Real-Time Rules](../architecture.md#real-time-rules) forbid locks, allocations and frees on the audio thread, so the audio thread can neither copy a `Project` (it holds a `std::vector` and `juce::String`s) nor destroy an instrument or the sample it owns. Every later feature that sends state to the engine (samples, synth, mixer) needs the same handoff.

## Decision

We will hand state to the audio thread through one shared mechanism, `RealtimeSnapshot<T>` (`beatrix/engine/RealtimeSnapshot.h`), a triple buffer for one writer and one reader thread:

- It holds three slots of `T`: one owned by the writer, one by the reader, and a middle one whose index sits in a lock-free `std::atomic<std::uint8_t>` together with a "fresh" bit.
- `publish(value)` (writer) assigns the value to the writer's slot, swaps that slot with the middle one and sets the fresh bit. It then resets the slot it got back to `T{}`, so a value the reader has left, or one it never took, is freed by the next `publish`.
- `read()` (reader) swaps its slot with the middle one only when the fresh bit is set and returns a reference to its slot. It is wait-free and never copies, allocates or frees; the reference stays valid until the next `read()`.

`Engine` keeps one `RealtimeSnapshot<State>` with the `Project` and an array of `std::shared_ptr<Instrument>`. `setProject` and `setInstrument` update the message thread's copy and publish it; `render` takes the newest snapshot at the start of each block. The audio thread never copies or destroys a `shared_ptr`, so the last reference to a replaced instrument always goes away on the message thread, at the next change after the audio thread has taken the new snapshot. The audio thread remembers which instrument opened each note and drops the note when that instrument is replaced or removed.

`EngineBridge` is a `ProjectDocument::Listener` that publishes the current project when it is created and every changed project after that, so edits in the GUI reach the engine at the next block.

`Engine::prepare` stays outside the handoff: the audio device calls it while no block is rendered.

## Alternatives Considered

- **A lock (`std::mutex` or `juce::SpinLock`) around the project** — the audio thread could wait for the message thread, and copying under the lock would still allocate.
- **`std::atomic<std::shared_ptr<Project>>`** — not lock-free on the supported compilers, and the audio thread could drop the last reference and free the project.
- **A lock-free FIFO of edit commands** — every edit would need its own command type and the engine would keep its own copy of the model; one snapshot of the whole state is simpler while the project is small.
- **A separate snapshot for the project and for the instruments** — a replaced instrument would only be freed by the next instrument change, and the audio thread could see a project and instruments that do not belong together.

## Consequences

- `setProject` and `setInstrument` are safe while `render` runs; every edit copies the whole `Project` on the message thread, which is cheap at 8 channels.
- A replaced or removed instrument (and later its sample) stays alive until the next `setProject` or `setInstrument` after the audio thread has left it. With `EngineBridge`, that is the next edit.
- `T` must be default-constructible and copy-assignable; `read()` must be called from one thread only, and `publish()` from one thread only.
- #58 can keep a sample swappable during playback by replacing the instrument, or by giving `SamplerInstrument` its own `RealtimeSnapshot<std::shared_ptr<const juce::AudioBuffer<float>>>`.
- #60 creates the `EngineBridge` next to the engine in `Main.cpp`.
