# feat(engine): reserve the per-track effect chain slot

- **Date:** 2026-12-07
- **Author:** @PanMikolaj
- **Issue:** #119
- **PR:** #PR_NUMBER

## What was done

- Added the abstract `Effect` (`prepare`, `process`) and `EffectChain`, which owns its effects and runs them in the order they were added.
- Every `MixerTrackProcessor`, the master's too, owns an `EffectChain` (`effects()`) and runs it before the volume and the pan.
- `MixerTrackProcessor::prepare` now also takes the maximum block size and prepares the chain; `Engine` passes its block size.
- In the MVP all chains are empty, so the sound is bit-identical; post-MVP effects can be added without changing the mixer.
- Recorded the decisions in ADR-0050.

## Interesting code

`src/engine/src/MixerTrackProcessor.cpp`: the chain runs on the same sample range before the gain and pan loop, so a fader move never changes what an effect hears.

```cpp
void MixerTrackProcessor::process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                                  const MixerTrack& track)
{
    // GCOVR_EXCL_BR_START: the failing branches only log and break into a debugger, which no test does
    jassert(buffer.getNumChannels() >= 2);
    jassert(startSample >= 0 && numSamples >= 0 && startSample + numSamples <= buffer.getNumSamples());
    // GCOVR_EXCL_BR_STOP

    chain.process(buffer, startSample, numSamples);

    const float target = juce::Decibels::decibelsToGain(track.volumeDb, minGainDb);
```

## Notes

- The contract had no block size in `MixerTrackProcessor::prepare`, which `EffectChain::prepare` needs, so its signature changed to `prepare(sampleRate, maximumBlockSize)`; announced in a comment on the issue (no issue is blocked by #119).
