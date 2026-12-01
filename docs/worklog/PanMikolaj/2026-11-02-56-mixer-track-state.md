# feat(model): add mixer track state

- **Date:** 2026-11-02
- **Author:** @PanMikolaj
- **Issue:** #56
- **PR:** #91

## What was done

- Added the `MixerTrack` struct (volume, pan, mute, solo) with `clamped()`.
- Added `Channel::mixer()` / `setMixer()` and `Project::master()` / `setMaster()`; the setters store clamped values.
- Both new fields take part in `operator==`, so `ProjectDocument` notifies listeners when the mixer changes.
- The engine's gain, pan and solo logic and the mixer strips can now read the mixer state from the model.
- Recorded the decision in ADR-0021.

## Interesting code

`src/model/include/beatrix/model/MixerTrack.h` and `src/model/src/MixerTrack.cpp` — a plain value type, and a free `clamped()` that keeps volume and pan in range.

```cpp
struct MixerTrack
{
    float volumeDb = 0.0F; // [minGainDb, maxGainDb]; minGainDb means silence
    float pan = 0.0F;      // −1 hard left … +1 hard right
    bool mute = false;
    bool solo = false;
    bool operator==(const MixerTrack&) const = default;
};

MixerTrack clamped(MixerTrack track)
{
    track.volumeDb = std::clamp(track.volumeDb, minGainDb, maxGainDb);
    track.pan = std::clamp(track.pan, -1.0F, 1.0F);
    return track;
}
```

## Notes

The defaulted `operator==` has a branch per field, so 100% branch coverage needed a test that changes each field on its own. `clamped()` does not handle NaN; values read from files need their own check in #46.
