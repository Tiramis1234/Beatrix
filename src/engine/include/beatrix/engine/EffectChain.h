#pragma once

#include <beatrix/engine/Effect.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <memory>
#include <vector>

namespace beatrix
{
// The effects of one mixer track, run in the order they were added. An empty chain leaves the signal untouched.
// add runs on the message thread before prepare and before the audio thread uses the chain; process runs on the audio
// thread and does not lock or allocate.
class EffectChain
{
public:
    void add(std::unique_ptr<Effect> effect); // message thread, before prepare
    void prepare(double sampleRate, int maxBlockSize);
    void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    [[nodiscard]] int size() const;

private:
    std::vector<std::unique_ptr<Effect>> effects;
};
} // namespace beatrix
