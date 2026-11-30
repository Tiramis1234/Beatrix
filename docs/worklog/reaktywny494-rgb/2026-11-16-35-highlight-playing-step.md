# feat(app): highlight the playing step

- **Date:** 2026-11-16
- **Author:** @reaktywny494-rgb
- **Issue:** #35
- **PR:** #108

## What was done

- `ChannelRack` takes a `Transport&` and polls `Transport::playheadStep()` from a 30 Hz timer, the same way `TransportBar` does, so the audio thread never posts to the GUI.
- The playing column is painted in its own pair of mockup colours (`accentPlaying`, `linePlaying`); hover and press still brighten it.
- A tick repaints only the column the playhead left and the column it entered; an unchanged step repaints nothing.
- A playhead outside 0–15 means nothing is highlighted. The rack reads the playhead once in its constructor, so it is right before the first tick.
- Nine new GUI tests with `FakeTransport`, ADR-0032. Mutation score 100%.

## Interesting code

`src/app/src/ChannelRack.cpp` — the timer polls the playhead and touches only the cells whose state changes.

```cpp
void ChannelRack::refreshPlayhead()
{
    const auto step = highlightedStepOf(transport_);
    if (step == highlightedStep_)
    {
        return; // the playhead did not move, so nothing repaints
    }
    highlightedStep_ = step;

    // Only the cells of the old and the new column change; setPlayhead leaves the others alone.
    for (auto& row : rows_)
    {
        for (int stepIndex = 0; stepIndex < stepsPerPattern; ++stepIndex)
        {
            row.cells.at(static_cast<std::size_t>(stepIndex))->setPlayhead(stepIndex == highlightedStep_);
        }
    }
}
```

## Notes

The highlight lags the audio by up to one tick (about 33 ms), the same as the transport bar's step counter.
