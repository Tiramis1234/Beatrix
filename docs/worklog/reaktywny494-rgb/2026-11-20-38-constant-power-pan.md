# feat(engine): apply constant-power pan

- **Date:** 2026-11-20
- **Author:** @reaktywny494-rgb
- **Issue:** #38
- **PR:** #124

## What was done

- `MixerTrackProcessor::process` applies the constant-power pan law on top of the volume: left × `cos θ`, right × `sin θ`, with `θ = (pan + 1) · π/4`.
- The pan follows the track through its own 20 ms ramp, and the angle is computed per sample, so moving the pan knob makes no click.
- The master processor is built with `appliesPan = false`, because the master has no pan control.
- Seven new unit tests. Coverage 100% / 100%, mutation score 100%.

## Interesting code

`src/engine/src/MixerTrackProcessor.cpp` — gain and pan are both smoothed, and the pan angle is turned into a left and right factor for every sample.

```cpp
for (int i = startSample; i < startSample + numSamples; ++i)
{
    const float factor = gain.getNextValue();
    const float angle = (pan.getNextValue() + 1.0F) * juce::MathConstants<float>::pi / 4.0F;
    const float left = panEnabled ? std::cos(angle) : 1.0F;
    const float right = panEnabled ? std::sin(angle) : 1.0F;
    buffer.setSample(0, i, buffer.getSample(0, i) * factor * left);
    buffer.setSample(1, i, buffer.getSample(1, i) * factor * right);
}
```

## Notes

The pan law puts a centred channel at about −3 dB per side, so level expectations in the existing engine, GUI and e2e tests were scaled by `centreGain = cos(π/4)`. No assertion was removed. The `appliesPan` constructor parameter was agreed in a comment on #38.
