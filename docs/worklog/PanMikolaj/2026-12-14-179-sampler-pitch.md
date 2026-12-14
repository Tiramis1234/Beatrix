# feat: pitch the sampler by ±24 semitones

- **Date:** 2026-12-14
- **Author:** @PanMikolaj
- **Issue:** #179
- **PR:** #183

## What was done

- `SamplerParams` got `pitchSemitones` (−24…+24, default 0), clamped by `clamped()`.
- `.btx` saves it as `"pitch"` in each sampler; a file without the key (saved before this change) loads 0, so the format version stays 1. Agreed the key with spyoox under #172, who is moving the format to version 2.
- `SamplerInstrument` plays the sample 2^(semitones / 12) times as fast with linear interpolation, without allocation on the audio thread; at pitch 0 the output is unchanged.
- The sampler editor has a Pitch card next to Gain, in whole semitones (`+3 st`).
- Decision in ADR-0056; the model, engine, app, architecture, status and UI docs are updated.

## Interesting code

`src/engine/src/SamplerInstrument.cpp`: one loop for every pitch. The position is a `double` in sample frames; the frame after the last counts as silence, so a pitched note fades out instead of holding its last value, and at a rate of 1 the fraction stays 0 and the sample is copied exactly.

```cpp
for (int frame = startSample; frame < startSample + numSamples && position < length; ++frame)
{
    const auto index = static_cast<int>(position);
    const auto fraction = static_cast<float>(position - index);
    for (int channel = 0; channel < 2; ++channel)
    {
        const int source = std::min(channel, lastSourceChannel);
        const float current = sample->getSample(source, index);
        // Past the last frame the sample goes on in silence.
        const float next = index + 1 < length ? sample->getSample(source, index + 1) : 0.0F;
        buffer.addSample(channel, frame, gain * (current + (fraction * (next - current))));
    }
    position += rate;
}
```

## Notes

- The Test plan's `pitch_card_writes_the_model` lives in the new `tests/gui/SamplerEditorTests.cpp`, as the issue's Files section asks; the older sampler editor tests stay in `InstrumentEditorTests.cpp`.
- Linear interpolation aliases at high pitches; a better interpolator can replace the inner loop later.
