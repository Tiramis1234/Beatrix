# feat(engine): play loaded samples as one-shots

- **Date:** 2026-11-02
- **Author:** @spyoox
- **Issue:** #58
- **PR:** #96

## What was done

- Added `SamplerInstrument`: it plays one sample from start to end on every `noteOn`. There is one voice, so a retrigger cuts the previous one, and `noteOff` is ignored.
- A mono sample plays on both output channels. The channel's `gainDb` is applied, with `minGainDb` as silence.
- Added `createInstrument(const Channel&)`: a new sampler for a sampler channel and `nullptr` for a synth channel, which stays silent until the synth exists.
- Tested on synthetic ramp buffers, so no audio file or device is needed.
- Recorded the decision in ADR-0026.

## Interesting code

`src/engine/src/SamplerInstrument.cpp` — `render` adds the sample in place. A sample that has ended makes `count` zero, so the voice stays silent without a flag.

```cpp
const int count = std::min(numSamples, sample->getNumSamples() - position);
const int lastSourceChannel = sample->getNumChannels() - 1;
for (int channel = 0; channel < 2; ++channel)
{
    buffer.addFrom(channel, startSample, *sample, std::min(channel, lastSourceChannel), position, count, gain);
}

position += count;
```

## Notes

Mutation testing showed that `position = 0` in `setSample` could never be observed, because `noteOn` resets the position anyway. The line was removed instead of testing it.
