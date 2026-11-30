# fix(app): close the channel rack review gaps from #103

- **Date:** 2026-11-09
- **Author:** @reaktywny494-rgb
- **Issue:** #104
- **PR:** #105

## What was done

- `StepCell` is a toggle button with a unique accessible title (`Channel 2 step 5`), and it no longer takes keyboard focus, so Enter after a click cannot toggle it again.
- Hovered and pressed cells are 10% brighter.
- The 16 columns share the whole width, so the last cell ends at the right padding at every rack width and column widths differ by at most 1 px.
- 12 new GUI tests: real mouse clicks instead of calling `onClick()`, and repaint counting through a `CachedComponentImage`.
- Mutation score went from 86% to 96%; every surviving mutant from #103 was killed, removed with the code or justified in the PR.

## Interesting code

`src/app/src/ChannelRack.cpp` — the width is split with integer arithmetic so the remainder spreads over the columns instead of being lost at the right edge.

```cpp
// Share the width available to the cells across the 16 columns, so the last cell ends at the padding.
std::array<int, stepsPerPattern> lefts{};
std::array<int, stepsPerPattern> widths{};
lefts.at(0) = stepsArea.getX();
for (int step = 0; step < stepsPerPattern; ++step)
{
    const auto index = static_cast<std::size_t>(step);
    widths.at(index) = (((step + 1) * available) / stepsPerPattern) - ((step * available) / stepsPerPattern);
    if (step > 0)
    {
        lefts.at(index) = lefts.at(index - 1) + widths.at(index - 1) + gapBefore(step);
    }
}
```

## Notes

Two mutants survived as `cxx_remove_void_call` artefacts: removing the same calls by hand made tests fail, so Mull's mutation never took effect in the binary.
