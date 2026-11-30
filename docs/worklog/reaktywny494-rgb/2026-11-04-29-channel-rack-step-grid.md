# feat(app): add the channel rack step grid

- **Date:** 2026-11-04
- **Author:** @reaktywny494-rgb
- **Issue:** #29
- **PR:** #103

## What was done

- `ChannelRack` shows one row per channel (number, name, `SMP` / `SYN` tag) with 16 step cells under a 1–16 header; every fourth step number is bold.
- New `StepCell` button: an active step is pink (`colours::accent`), inactive steps alternate in groups of four. A click toggles the step through `ProjectDocument::modify`.
- `ChannelRack` listens to `ProjectDocument` and refreshes the grid on every model change, rebuilding the rows when the channel count changes.
- Five GUI tests in `tests/gui/ChannelRackTests.cpp` and ADR-0029.
- Mutation score on the changed GUI code: 86%.

## Interesting code

`src/app/src/StepCell.cpp` — the cell's colour: on is the accent, off alternates in groups of four so the beats of the bar stay visible.

```cpp
void StepCell::paintButton(juce::Graphics& g, bool /*highlighted*/, bool /*down*/)
{
    g.setColour(isStepOn() ? colours::accent : inactiveColour());
    g.fillRoundedRectangle(getLocalBounds().toFloat(), cornerSize);
}

juce::Colour StepCell::inactiveColour() const
{
    // The groups of four alternate, so the beats of the bar stay visible.
    return ((step_ / stepsPerGroup) % 2) == 0 ? colours::line : colours::panel;
}
```

## Notes

The review of this PR found several gaps (keyboard focus, width remainder, accessibility, hover feedback); they were fixed in #104.
