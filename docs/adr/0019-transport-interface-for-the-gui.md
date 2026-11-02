# ADR-0019: Transport interface for the GUI

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #31

## Context

The transport bar starts and stops playback and shows the playing step, but the engine that plays does not exist yet: the audio device and `EngineTransport` arrive in #60, and other issues (#35) also need the playhead. The GUI must stay a thin layer ([ADR-0011](0011-gui-library-and-gui-tests.md)), its component tests must run without an audio device, and the playhead moves on the audio thread while the GUI runs on the message thread ([Real-Time Rules](../architecture.md#real-time-rules)).

## Decision

- We will define `beatrix::Transport` in `beatrix_gui` (`beatrix/gui/Transport.h`): `play()`, `stop()`, `isPlaying()` and `playheadStep()` (−1 when stopped). GUI components depend on this interface, never on the engine.
- `TransportBar(ProjectDocument&, Transport&)` calls `play`/`stop` from its buttons and polls `isPlaying()` and `playheadStep()` with a `juce::Timer` at 30 Hz, so the implementation can publish the playhead from the audio thread through atomics.
- Tempo edits go through `ProjectDocument::modify`; `Project::setTempo` does the clamping to 40–300 BPM and the rounding to 0.1 BPM. The tempo field refreshes from the document in the same timer, so the transport bar needs no `ProjectDocument::Listener`.
- `MainComponent` takes the document and the transport by reference; `Main.cpp` owns them. Until #60, `Main.cpp` uses `IdleTransport`, which remembers play/stop and reports step 1 without making sound; #60 replaces it with `EngineTransport`.
- GUI tests use `tests/gui/support/FakeTransport.h` and find the controls by component ID (`play`, `stop`, `stepCounter`, `tempo`, `tempoDown`, `tempoUp`).

## Alternatives Considered

- **`TransportBar` talks to the engine directly** — no interface, but the GUI tests would need an engine and an audio device, and the bar could not be built before #60.
- **Push the playhead to the GUI with messages from the audio thread** — no polling, but posting messages from the audio thread allocates, which the real-time rules forbid.
- **`TransportBar` as a `ProjectDocument::Listener` for the tempo** — updates immediately, but adds a base class outside the issue's contract; the 30 Hz timer already runs and keeps the field current within one frame.

## Consequences

- #60 only has to implement `Transport` and pass it to `MainComponent`; #35 can poll the same `playheadStep()`.
- The step counter lags the audio by up to one timer tick (about 33 ms), which is invisible for a step counter.
- Until #60 lands, Play in the running app only turns pink; no sound is produced.
