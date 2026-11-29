# feat(engine): apply track and master volume

- **Date:** 2026-11-02
- **Author:** @spyoox
- **Issue:** #37
- **PR:** #95

## What was done

- Added `MixerTrackProcessor`, which multiplies a stereo range by the gain of a track's volume.
- Every channel now renders into its own buffer, gets its channel volume, and the sum gets the master volume last.
- The gain follows the volume in a 20 ms linear ramp, so moving a fader makes no click. The first block after `prepare` takes the volume at once.
- `-60 dB` (`minGainDb`) is silence, up to `+6 dB`.
- Merged with the lock-free project snapshots (#59): the mixer reads the project of the snapshot that the block renders with.
- Recorded the decision in ADR-0025.

## Interesting code

`src/engine/src/MixerTrackProcessor.cpp` — the target gain is set from the track, and a `juce::SmoothedValue` walks to it sample by sample.

```cpp
const float target = juce::Decibels::decibelsToGain(track.volumeDb, minGainDb);
if (hasVolume)
{
    gain.setTargetValue(target);
}
else
{
    gain.setCurrentAndTargetValue(target);
    hasVolume = true;
}

for (int i = startSample; i < startSample + numSamples; ++i)
{
    const float factor = gain.getNextValue();
    buffer.setSample(0, i, buffer.getSample(0, i) * factor);
    buffer.setSample(1, i, buffer.getSample(1, i) * factor);
}
```

## Notes

Surviving mutants in the channel buffer clearing were removed by simplifying the code rather than adding tests for behaviour nobody could observe.
