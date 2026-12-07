#include <beatrix/engine/EffectChain.h>

#include <memory>
#include <utility>

namespace beatrix
{
void EffectChain::add(std::unique_ptr<Effect> effect)
{
    effects.push_back(std::move(effect));
}

void EffectChain::prepare(double sampleRate, int maxBlockSize)
{
    for (const auto& effect : effects)
    {
        effect->prepare(sampleRate, maxBlockSize);
    }
}

void EffectChain::process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    for (const auto& effect : effects)
    {
        effect->process(buffer, startSample, numSamples);
    }
}

int EffectChain::size() const
{
    return static_cast<int>(effects.size());
}
} // namespace beatrix
