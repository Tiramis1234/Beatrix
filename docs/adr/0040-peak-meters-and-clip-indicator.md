# ADR-0040: Peak meters and the clip indicator

- **Status:** Accepted
- **Date:** 2026-11-29
- **Issue:** #40

## Context

The mixer strips ([ADR-0027](0027-mixer-strips-in-the-gui.md)) and the transport bar must show how loud each channel and the master are, and when the master clips. The levels exist only on the audio thread, in the channel buffers and the output ([ADR-0025](0025-track-and-master-volume.md)), and the GUI runs on the message thread, so they have to cross without locks ([Real-Time Rules](../architecture.md#real-time-rules)). The issue fixes the engine's side: `Engine::trackPeak(int)` and `masterPeak()` return the peak since the last call and reset it, `masterClipped()` and `resetMasterClip()` handle the clip, and the master has no limiter.

The master is shown twice, as the pink bars in the transport bar and as the pink bars of the Master strip, and reading a peak resets it. Two meters reading the engine on their own would each get only the part of the peak the other left.

## Decision

We will measure in the engine with `PeakMeter`: `measure()` runs on the audio thread and keeps the larger of the stored and the new peak of each channel in an `std::atomic<float>` with a compare-and-swap loop; `take()` reads both with `exchange(0)`. A sample above 1.0 (0 dBFS) latches an `std::atomic<bool>` that only `resetClip()` clears; reading the peak does not. The engine owns one `PeakMeter` per channel and one for the master. A channel is measured after its volume, pan, mute and solo, and the master after the master volume, so the meters show what is heard. A channel without an instrument, or a stopped engine, measures nothing; a previewed channel is measured like any other.

We will add `LevelMonitor` in `beatrix_gui` as the only reader of the engine's peaks. A 30 Hz timer calls `poll()`, which reads every track and the master once and passes the same `Levels` to every `LevelMonitor::Listener`. `MixerView` and `TransportBar` are listeners, set with `setLevelMonitor`, and `MainComponent` owns the monitor. `resetMasterClip()` clears the clip in the engine and polls at once, so both clip lamps go dark together.

`LevelMeter` is a passive component: two bars on a scale from −60 dBFS to 0 dBFS that rise to the peak they are given and otherwise fall 1 dB per poll (about 30 dB/s). It is vertical in a strip and horizontal in the transport bar, cream for a channel and pink for the master. The master meters show a round clip lamp, pink while the master has clipped; a click clears it and calls the handler that tells the monitor.

## Alternatives Considered

- **Each meter polls the engine itself** — no monitor, but two master meters would steal peaks from each other, and the contract's read-and-reset behaviour would have to change.
- **Keep the peaks in the engine until every reader has seen them** — fixes the stealing but needs a count of readers and a protocol on the audio side; the monitor keeps the engine simple.
- **Only one master meter** — avoids the problem but leaves out the master meter that the mockup shows in the transport bar or in the Master strip.
- **Compute the peaks in the GUI from a copy of the output** — needs a lock-free ring buffer of audio, far more than two floats per track.
- **A limiter on the master** — the issue says there is none, so the clip lamp is the only warning.

## Consequences

- The meters report the peak of the whole block, which at a typical 512-sample block is about 10 ms, and the GUI sees one block in about three; a peak is never lost, because each read returns the largest since the previous one.
- The audio thread pays two `getMagnitude` calls and a compare-and-swap per channel and block. `measure()` does not lock, allocate or do I/O.
- `trackPeak` has one reader per track. Anything else that needs the levels, such as the WAV export, must read from the monitor or measure on its own.
- A removed channel's peak is not reset: the meter of its index shows the channel that took the index, and the engine reports no peak for a channel without an instrument.
- The meters have no "L" and "R" captions, as the mockup has in the transport bar, and no peak hold line.
