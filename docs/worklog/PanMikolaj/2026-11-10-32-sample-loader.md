# feat(engine): load an audio file into a sampler channel

- **Date:** 2026-11-10
- **Author:** @PanMikolaj
- **Issue:** #32
- **PR:** #106

## What was done

- Added `SampleLoader` in `engine`: it reads WAV, AIFF and FLAC into the `std::shared_ptr<const juce::AudioBuffer<float>>` that `SamplerInstrument::setSample` takes.
- Mono stays mono; a file with more than two channels keeps its first two.
- A file at another sample rate is resampled to the target rate with `juce::LagrangeInterpolator`.
- A file that cannot be opened or read gives a readable error and no audio.
- Files are opened through an injected `StreamOpener`, so the unit tests never touch the real filesystem.
- Recorded the decision in ADR-0030.

## Interesting code

`src/engine/src/SampleLoader.cpp` — resampling one channel at a time; frames past the end of the source are read as silence instead of wrapping around.

```cpp
juce::AudioBuffer<float> resample(const juce::AudioBuffer<float>& source, double sourceRate, double targetRate)
{
    const double ratio = sourceRate / targetRate; // input frames per output frame
    const int length = juce::roundToInt(source.getNumSamples() / ratio);
    juce::AudioBuffer<float> resampled(source.getNumChannels(), length);
    for (int channel = 0; channel < source.getNumChannels(); ++channel)
    {
        juce::LagrangeInterpolator interpolator;
        // No wrap-around: frames past the end of the source are read as silence.
        interpolator.process(ratio, source.getReadPointer(channel), resampled.getWritePointer(channel), length,
                             source.getNumSamples(), 0);
    }
    return resampled;
}
```

## Notes

GCC adds exception cleanup branches for `registerFormat(new X())` and `createReaderFor(std::move(stream))` that no test can reach; they are excluded with `GCOVR_EXCL_BR_START/STOP`. The one surviving mutant (`approximatelyEqual` → 0) is equivalent.
