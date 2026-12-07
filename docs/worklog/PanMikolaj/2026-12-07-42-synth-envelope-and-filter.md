# feat(engine): add synth envelope and filter

- **Date:** 2026-12-07
- **Author:** @PanMikolaj
- **Issue:** #42
- **PR:** #157

## What was done

- Added `Instrument::reset()`: after `stop()` the engine releases the open notes and then resets every instrument, so no tail outlives a stop. The sampler and the synth implement it.
- `SynthInstrument` now has a linear ADSR amplitude envelope (`juce::ADSR`) from `SynthParams`.
- A retrigger fades the old note out over 5 ms next to the new one, so it does not click.
- Added a low-pass state-variable filter (`juce::dsp::StateVariableTPTFilter`) with cutoff and resonance; 20 kHz opens it, and the fading note keeps its own filter.
- The envelope, cutoff and resonance in the synth view of the instrument editor now change the sound.
- Recorded the decisions in ADR-0049.

## Interesting code

`src/engine/src/SynthInstrument.cpp`: on a retrigger the note that sounds becomes the fading voice. Swapping the two filters hands it the state of its filter without allocating on the audio thread, and the new note starts with a filter at rest.

```cpp
void SynthInstrument::noteOn()
{
    if (envelope.isActive() && level > 0.0F)
    {
        fadePhase = phase;
        fadeLevel = level;
        fadeLeft = declickSamples;
        std::swap(filter, fadeFilter); // moves the buffers of the filter state, so it does not allocate
    }
    filter.reset();
    envelope.reset();
    envelope.noteOn();
    level = 0.0F;
    phase = 0.0;
}
```

## Notes

`juce::ADSR::setParameters` recomputes a running release from the sustain level, so with sustain 0 it cut the tail; the synth now sets the parameters only when they change. The work was split over two sessions (2026-12-02 envelope and reset, 2026-12-07 filter).
