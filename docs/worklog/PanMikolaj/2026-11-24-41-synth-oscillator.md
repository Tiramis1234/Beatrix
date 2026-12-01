# feat(engine): add synth oscillator

- **Date:** 2026-11-24
- **Author:** @PanMikolaj
- **Issue:** #41
- **PR:** #128

## What was done

- Added `SynthInstrument`: a monophonic oscillator that implements `Instrument`, with sine, saw, square and triangle waves.
- Pitch comes from `SynthParams::note` (equal temperament, A4 = 440 Hz) and gain from `SynthParams::gainDb`.
- `noteOn` opens a plain gate and restarts the phase at 0; `noteOff` closes it.
- Saw and square are band-limited with a two-sample polyBLEP.
- `createInstrument` returns a `SynthInstrument` for synth channels, so synth channels now make sound in the app.
- Recorded the decision in ADR-0038.

## Interesting code

`src/engine/src/SynthInstrument.cpp` — polyBLEP smooths the jump of a saw over the sample before and the sample after it; the square uses the same correction at both of its jumps.

```cpp
double polyBlep(double phase, double increment)
{
    if (phase < increment)
    {
        const double x = phase / increment;
        return x + x - (x * x) - 1.0;
    }
    if (phase > 1.0 - increment)
    {
        const double x = (phase - 1.0) / increment;
        return (x * x) + x + x + 1.0;
    }
    return 0.0;
}
```

## Notes

Mutation score 95%; the three survivors are equivalent (the polyBLEP boundaries and the phase wrap). `Instrument::reset()` was not on `main`, so a released synth note keeps its tail frozen; #42 adds it.
