# feat(model): add project tempo and step patterns

- **Date:** 2026-10-28
- **Author:** @PanMikolaj
- **Issue:** #53
- **PR:** #67

## What was done

- Added the first slice of the project data model: `Pattern` (16 steps, off by default), `Channel` (holds a `Pattern`) and `Project` (tempo and channels).
- Tempo is clamped to 40–300 BPM, defaults to 120 and is rounded to 0.1 BPM.
- A project has 1–8 channels, 8 by default: `addChannel` refuses a ninth and `removeChannel` refuses the last one or an invalid index.
- All three are copyable value types with a defaulted `operator==`, so the engine and GUI can compare snapshots.

## Interesting code

`src/model/src/Project.cpp` — clamping and rounding the tempo fit on one line; the boundary tests (39.9, 40, 300, 300.1, 128.04, 128.06) pin it down.

```cpp
void Project::setTempo(double newBpm)
{
    bpm = std::round(std::clamp(newBpm, minTempo, maxTempo) * 10.0) / 10.0;
}

Channel& Project::channel(int index)
{
    jassert(isValidChannel(index)); // GCOVR_EXCL_BR_LINE: the failing branch would index out of bounds
    return channels[static_cast<size_t>(index)];
}
```

## Notes

The `jassert` branches cannot be reached by a test, so they are excluded from branch coverage with an inline justification. The `mutation` job reported "No mutants found" for this pull request, because Mull skipped files new to the branch; that was fixed later in #85.
