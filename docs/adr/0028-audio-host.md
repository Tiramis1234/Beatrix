# ADR-0028: Audio host and engine transport

- **Status:** Accepted
- **Date:** 2026-11-03
- **Issue:** #60

## Context

The engine can render a project into a buffer ([ADR-0023](0023-instrument-interface.md), [ADR-0024](0024-realtime-snapshot-handoff.md)) and the transport bar can start and stop a `Transport` ([ADR-0019](0019-transport-interface-for-the-gui.md)), but the running app still used `IdleTransport` and never opened an audio device. The GUI tests must stay headless: they cannot open WASAPI or ALSA.

## Decision

- We will add `AudioHost` in `beatrix_gui`. It owns the `Engine`, an `EngineBridge` onto the document, and a `juce::AudioDeviceManager`. It is an `AudioIODeviceCallback`: `audioDeviceAboutToStart` calls `Engine::prepare` with the device sample rate and block size; the callback renders one stereo block and copies it to the device channels (extra channels are cleared; a null channel pointer is skipped).
- The constructor does not open a device. Tests call `aboutToStart` and the callback with a `FakeAudioDevice`. The app opens the default output with `deviceManager().initialiseWithDefaultDevices(0, 2)` after the window exists. The settings dialog in #36 will replace that default.
- `AudioHost` is a `ProjectDocument::Listener`. It gives every channel an instrument from `createInstrument` and rebuilds a channel when its instrument type changes, or every channel when the channel count changes. Mixer edits do not rebuild, so a playing note is not cut.
- `MainComponent` owns the `ProjectDocument`, the `AudioHost` and an `EngineTransport` that implements `Transport` over the engine. `Main.cpp` no longer holds `IdleTransport` or the document.
- `EngineTransport` forwards `play`, `stop`, `isPlaying` and `playheadStep` to the engine.

## Alternatives Considered

- **Open the default device in the `AudioHost` constructor** — one call site, but every GUI test that constructs `MainComponent` would open hardware and fail or hang on CI.
- **Rebuild instruments on every document change** — simpler, but a mixer tweak would replace the instrument and drop the sounding note.
- **Keep `MainComponent(ProjectDocument&, Transport&)` and own the host in `Main.cpp`** — matches the old tests, but the issue requires the component to own the document and the host so the window is the whole playback graph.

## Consequences

- Play in the running app starts the engine. There is no sample file yet (#34), so the default sampler channels are silent until a test or later issue loads an in-memory buffer.
- A device restart (`aboutToStart` with a new rate or block size) prepares the engine again while no block is being rendered.
- GUI layout tests construct `MainComponent()` and no longer inject a fake transport; `TransportBar` tests still use `FakeTransport`.
- Offline E2E of a known pattern lives in `tests/e2e/` (`beatrix_e2e_tests`, CTest label `e2e`) and does not open a device.
