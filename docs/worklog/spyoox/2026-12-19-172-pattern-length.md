# feat: choose the pattern length of 16, 24, 32 or 64 steps

- **Date:** 2026-12-19
- **Author:** @spyoox
- **Issue:** #172
- **PR:** #188

## What was done

- `Project::stepCount()` / `setStepCount()` (16, 24, 32 or 64; anything else is rejected). `Pattern` stores 64 steps, so a shorter length only hides the steps beyond it and a longer one brings them back.
- `.btx` format version 2: `"stepCount"` and 64 steps per channel. Version 1 files (no step count, 16 steps) still load as 16 steps; the version 2 fixture and a regression test pin both.
- `StepClock::setStepCount`, passed by the engine in every block, so the loop wraps at the step count, also when it changes while playing. The WAV export renders `loops x stepCount` steps.
- The channel rack has a Steps selector under the title. The grid keeps a minimum column width of 32 px and scrolls sideways when the columns do not fit; the step numbers follow it. The transport bar's step counter shows the new total.
- Added ADR-0059, the `ChannelRackStepCountTests.cpp` tests and unit, regression and engine tests for each layer.

## Interesting code

`src/model/src/ProjectFile.cpp` — the reader of the format version 2 and the migration of version 1 in one place:

```cpp
const int version = readFormatVersion(root);

Project project;
// Version 1 has no step count and every pattern has 16 steps, which is the project's default length.
if (version > version1)
{
    const auto stepCount = member(root, "stepCount");
    if (!project.setStepCount(readInt(stepCount)))
    {
        failAt(stepCount.path);
    }
}
const int stepsInFile = version == version1 ? version1StepsPerPattern : maxStepsPerPattern;
```

## Notes

- A clock that is past the end of a shortened pattern starts again at step 0 instead of playing a hidden step.
- The horizontal scrollbar takes 10 px from the rows, so the row height is calculated without them; otherwise the rows that just fit would get a vertical scrollbar too.
- The channel names scroll away with the columns; keeping them in place is noted in ADR-0059 as a possible follow-up.