#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace beatrix
{
// One audio effect in a track's EffectChain. prepare runs before the audio thread uses the effect, on the thread that
// prepares the engine; it may allocate. process runs on the audio thread, so it may not lock, allocate or do I/O.
class Effect
{
public:
    Effect() = default;
    Effect(const Effect&) = default;
    Effect(Effect&&) = default;
    Effect& operator=(const Effect&) = default;
    Effect& operator=(Effect&&) = default;
    virtual ~Effect() = default;
    virtual void prepare(double sampleRate, int maxBlockSize) = 0;
    // In place on a stereo buffer: changes only the samples [startSample, startSample + numSamples).
    virtual void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) = 0;
};
} // namespace beatrix
