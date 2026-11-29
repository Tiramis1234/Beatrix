# feat(mixer): add peak meters and clip indicator

- **Date:** 2026-11-29
- **Author:** @spyoox
- **Issue:** #40
- **PR:** #139

## What was done

- The engine measures the stereo peak of every channel after its volume, pan, mute and solo, and of the master after the master volume. `Engine::trackPeak`, `masterPeak`, `masterClipped` and `resetMasterClip` hand them to the message thread through atomics, without locks.
- The master has no limiter: a sample above 0 dBFS latches the clip flag until it is reset.
- Added `LevelMeter`, a stereo meter on a −60 to 0 dBFS scale that falls 1 dB per poll. Every mixer strip has one (cream for a channel, pink for the master), and the transport bar has a horizontal pink master meter next to the `MASTER` caption.
- Both master meters have a clip lamp that stays lit until it is clicked.
- Added `LevelMonitor`, the only reader of the engine's peaks: reading a peak resets it, and the master is shown twice, so it reads once at 30 Hz and gives the same values to the mixer and the transport bar.
- Recorded the decision in ADR-0040.

## Interesting code

`src/engine/src/PeakMeter.cpp` — the audio thread keeps the larger peak with a compare-and-swap loop, so a peak that the GUI has just read and reset is never stored a second time.

```cpp
void raise(std::atomic<float>& stored, float value)
{
    float current = stored.load();
    while (value > current && !stored.compare_exchange_weak(current, value))
    {
    }
}
```

## Notes

The issue's read-and-reset API has one reader per track, but the master has two meters. The first idea was to let each meter poll the engine; that would have made them steal peaks from each other, so the polling moved into one `LevelMonitor` that notifies its listeners.
