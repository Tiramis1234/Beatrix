# feat(engine): apply mute and solo

- **Date:** 2026-11-20
- **Author:** @reaktywny494-rgb
- **Issue:** #39
- **PR:** #123

## What was done

- New `beatrix::isAudible` and `anyChannelSoloed` in `model` (`MixerRules.h`): solo is additive, mute wins over solo, the master's mute and solo are ignored, and an invalid index is not audible.
- `Engine::mixChannels` gives an inaudible channel the volume `minGainDb`, so it fades out and in over the existing 20 ms ramp instead of clicking. Its instrument keeps rendering, so unmuting mid-sample is seamless.
- `stop()` resets the mixer gains, so changes made while stopped apply from the first sample of the next playback.
- 18 new unit tests and ADR-0034. Mutation score 92%; the two survivors read past the end of a vector, which no test can check deterministically.

## Interesting code

`src/engine/src/Engine.cpp` — mute and solo reuse the volume ramp: an inaudible channel is processed as if its fader were at the bottom.

```cpp
const bool anySoloed = anyChannelSoloed(project);
for (int channel = 0; channel < project.channelCount(); ++channel)
{
    if (instrumentAt(channel) != nullptr)
    {
        const auto index = static_cast<std::size_t>(channel);
        auto& channelBuffer = channelBuffers.at(index);
        MixerTrack track = project.channel(channel).mixer();
        if (!isAudible(track, anySoloed))
        {
            track.volumeDb = minGainDb;
        }
        channelProcessors.at(index).process(channelBuffer, 0, numSamples, track);
        buffer.addFrom(0, 0, channelBuffer, 0, 0, numSamples);
        buffer.addFrom(1, 0, channelBuffer, 1, 0, numSamples);
    }
}
```

## Notes

The rules live in `model`, not in the engine, so the GUI and the WAV export (#47) can reuse them.
