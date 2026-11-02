#include <beatrix/model/Channel.h>

namespace beatrix
{
const juce::String& Channel::name() const
{
    return channelName;
}

bool Channel::setName(const juce::String& newName)
{
    const juce::String trimmed = newName.trim();

    if (trimmed.isEmpty())
    {
        return false;
    }

    channelName = trimmed;
    return true;
}

InstrumentType Channel::instrument() const
{
    return instrumentType;
}

void Channel::setInstrument(InstrumentType type)
{
    instrumentType = type;
}

const SamplerParams& Channel::sampler() const
{
    return samplerParams;
}

void Channel::setSampler(const SamplerParams& params)
{
    samplerParams = clamped(params);
}

const SynthParams& Channel::synth() const
{
    return synthParams;
}

void Channel::setSynth(const SynthParams& params)
{
    synthParams = clamped(params);
}

const MixerTrack& Channel::mixer() const
{
    return mixerTrack;
}

void Channel::setMixer(const MixerTrack& track)
{
    mixerTrack = clamped(track);
}
} // namespace beatrix
