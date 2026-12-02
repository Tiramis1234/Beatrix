#include <beatrix/engine/SamplerInstrument.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace beatrix
{
void SamplerInstrument::setSample(std::shared_ptr<const juce::AudioBuffer<float>> newSample)
{
    const bool usable = newSample != nullptr && newSample->getNumChannels() > 0;
    sample = usable ? std::move(newSample) : nullptr;
    voiceActive = false; // the next noteOn starts from the first frame, so the position needs no reset
}

void SamplerInstrument::prepare(double /*sampleRate*/, int /*maximumBlockSize*/)
{
}

void SamplerInstrument::update(const Channel& channel)
{
    gain = juce::Decibels::decibelsToGain(channel.sampler().gainDb, minGainDb);
}

void SamplerInstrument::noteOn()
{
    voiceActive = true;
    position = 0;
}

void SamplerInstrument::noteOff()
{
}

void SamplerInstrument::reset()
{
    voiceActive = false;
}

void SamplerInstrument::render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (!voiceActive || sample == nullptr)
    {
        return;
    }

    const int count = std::min(numSamples, sample->getNumSamples() - position);
    const int lastSourceChannel = sample->getNumChannels() - 1;
    for (int channel = 0; channel < 2; ++channel)
    {
        buffer.addFrom(channel, startSample, *sample, std::min(channel, lastSourceChannel), position, count, gain);
    }

    position += count; // at the end of the sample count is 0, so the voice stays silent until the next noteOn
}
} // namespace beatrix
