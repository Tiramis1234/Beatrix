# ADR-0042: Reloading samples when the device sample rate changes

- **Status:** Accepted
- **Date:** 2026-12-01
- **Issue:** #115

## Context

`SampleManager` resamples a sample once, to `AudioHost::sampleRate()`, when its path changes ([ADR-0031](0031-default-project-and-sample-loading.md)). Since the audio settings dialog ([ADR-0033](0033-audio-settings-in-user-settings.md)) the user can switch the device or its rate, and the samples then played at the wrong pitch. `audioDeviceAboutToStart` may run on a device thread, the loads run on the loader pool, and the samples are handed to the host on the message thread. The issue asks for a reload at the new rate, nothing at the same rate, and no silence gap or audio-thread allocation while the reload runs.

## Decision

- `AudioHost::audioDeviceAboutToStart` swaps the stored rate (`std::atomic::exchange`) and, only when it differs from the previous one, calls `triggerAsyncUpdate()`. The `juce::AsyncUpdater` calls the handler set with `setSampleRateChangeHandler(handler)` on the message thread with the current rate. A setter with a private `std::function` replaces the public `onSampleRateChanged` member of the issue's contract, like the other handlers in the module, because clang-tidy rejects public data members (agreed on #115).
- `SampleManager::reloadAll()` starts a load of every non-empty path at the current rate through the same pool and queue as a normal load. The host keeps the old buffers until the new ones are applied, so playback continues at the old pitch for the length of the reload instead of going silent, and the audio thread only swaps instruments as before.
- Every load result carries the rate it was loaded at, and `handleAsyncUpdate` drops a result whose rate is no longer the device's. A rate change during a load therefore never applies a buffer at the old rate; the reload started for the new rate replaces it.
- `MainComponent` connects the two: the rate change handler calls `reloadAll()`.
- `AudioHost::dispatchPendingMessages()` delivers a posted change at once, like `SampleManager::finishPendingLoads()`, so the GUI tests can run without a message loop.

## Alternatives Considered

- **Call the handler directly from `aboutToStart`** — simpler, but it would touch the document and start loads from a device thread.
- **Resample the loaded buffers in the engine on `prepare`** — needs no file access, but allocates on the device thread and degrades quality with every rate change, since it resamples already resampled audio.
- **Clear the samples until the reload finishes** — avoids playing at the wrong pitch, but leaves a silence gap the issue rules out.

## Consequences

- During a reload the old samples play at the wrong pitch for a short time.
- A sample whose file has gone since it was loaded is cleared by the reload and reported like any failed load.
- Every rate change reads all sample files again; with eight channels this is a few short reads on the loader thread.
