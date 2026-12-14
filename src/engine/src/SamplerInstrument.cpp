#include <beatrix/engine/SamplerInstrument.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

namespace beatrix
{
namespace
{
constexpr double semitonesPerOctave = 12.0;
} // namespace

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
    rate = std::exp2(static_cast<double>(channel.sampler().pitchSemitones) / semitonesPerOctave);
}

void SamplerInstrument::noteOn()
{
    voiceActive = true;
    position = 0.0;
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

    const int length = sample->getNumSamples();
    const int lastSourceChannel = sample->getNumChannels() - 1;
    // At the end of the sample the loop does not run, so the voice stays silent until the next noteOn.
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
}
} // namespace beatrix
