# feat(app): add play, stop and tempo controls

- **Date:** 2026-11-02
- **Author:** @HeGz12
- **Issue:** #31
- **PR:** #90

## What was done

- Added the `Transport` interface (`play`, `stop`, `isPlaying`, `playheadStep`) that the GUI controls playback through, and filled the `TransportBar` with Stop, Play, a step counter and the tempo controls.
- Play starts the transport and turns pink while it plays; Stop stops it and the counter returns to `01 / 16`.
- The counter shows the playhead step as `NN / 16`, polled at 30 Hz.
- −/+ change the tempo by 0.1 BPM, and a double-click lets you type it; both go through `ProjectDocument::modify`, which keeps it within 40–300 BPM. Text that is not a number is ignored.
- `Main.cpp` used an `IdleTransport` (no sound) until #60 added the engine; ADR-0019 records the interface.

## Interesting code

`src/app/src/TransportBar.cpp` — a typed tempo is checked before it reaches the model, because `getDoubleValue()` would read any text as 0 and clamp it to 40 BPM.

```cpp
void TransportBar::applyTypedTempo()
{
    const auto text = tempo_.getText().trim();
    // getDoubleValue() reads anything that is not a number as 0, which would clamp to 40 BPM.
    if (text.containsOnly("0123456789.") && text.containsAnyOf("0123456789"))
    {
        const double bpm = text.getDoubleValue();
        document_.modify([bpm](Project& project) { project.setTempo(bpm); });
    }
    refresh(); // shows the clamped and rounded tempo, or the old one for text that is not a number
}
```

## Notes

The GUI tests fire the 30 Hz timer with `juce::Timer::callPendingTimersSynchronously()` instead of running a message loop. To compare the bar with the mockup, it was rendered into a `juce::SoftwareImageType` image, because the default Direct2D image on Windows came out blank.
