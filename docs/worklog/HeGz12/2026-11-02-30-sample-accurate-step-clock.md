# feat(engine): add a sample-accurate step clock

- **Date:** 2026-11-02
- **Author:** @HeGz12
- **Issue:** #30
- **PR:** #86

## What was done

- Added `StepClock` to the engine: `prepare(sampleRate)`, `setTempo(bpm)`, `reset()` and `advance(numSamples, events)`, which reports every 1/16 step that starts in a block with its sample offset and step number (0 to 15).
- A step starts on the first sample at or after its exact start, so 120 BPM at 44.1 kHz gives 0, 5513, 11025, … The positions are the same for any block size and do not drift over ten minutes.
- A tempo change applies from the next step; the pattern wraps from step 16 to step 1; steps that do not fit the event buffer are dropped while the clock keeps counting.
- Nine unit tests in `tests/unit/StepClockTests.cpp`; the decision is recorded in ADR-0017.

## Interesting code

`src/engine/src/StepClock.cpp` — the start of the next step is computed from the start of the current tempo segment, not by adding one step length per step, so rounding errors do not add up.

```cpp
// A step starts on the first sample at or after its exact start.
std::int64_t firstSampleAt(double exactStart)
{
    return static_cast<std::int64_t>(std::ceil(exactStart - sampleTolerance));
}

double StepClock::nextStepStart() const
{
    // Multiplying instead of adding one step length per step keeps the rounding error from accumulating.
    return segmentStart + (static_cast<double>(segmentSteps) * stepLength());
}
```

## Notes

The first version added one step length per step to a `double`. After many steps it reached 14400000.0000001 instead of 14400000, and `ceil` moved the step one sample late. Multiplying from the segment start, plus a 1e-6 sample tolerance, fixed it.
