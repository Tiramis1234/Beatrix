#include <beatrix/engine/InstrumentFactory.h>
#include <beatrix/engine/SamplerInstrument.h>
#include <beatrix/gui/AudioHost.h>

#include <cstddef>
#include <memory>
#include <utility>

namespace beatrix
{
AudioHost::AudioHost(ProjectDocument& document) : document_(document), bridge_(document, engine_)
{
    syncInstruments(document.project());
    document_.addListener(this);
    deviceManager_.addAudioCallback(this);
}

AudioHost::~AudioHost()
{
    document_.removeListener(this);
    deviceManager_.removeAudioCallback(this);
}

juce::AudioDeviceManager& AudioHost::deviceManager()
{
    return deviceManager_;
}

Engine& AudioHost::engine()
{
    return engine_;
}

double AudioHost::sampleRate() const
{
    return sampleRate_.load();
}

void AudioHost::setSample(int channelIndex, const std::shared_ptr<const juce::AudioBuffer<float>>& sample)
{
    if (channelIndex < 0 || channelIndex >= Project::maxChannels)
    {
        return;
    }
    const auto index = static_cast<std::size_t>(channelIndex);
    samples_.at(index) = sample;
    if (instrumentTypes_.at(index) == InstrumentType::sampler)
    {
        engine_.setInstrument(channelIndex, buildInstrument(channelIndex, document_.project().channel(channelIndex)));
    }
}

void AudioHost::setSampleRateChangeHandler(SampleRateChangeHandler handler)
{
    sampleRateChangeHandler_ = std::move(handler);
}

void AudioHost::dispatchPendingMessages()
{
    handleUpdateNowIfNeeded();
}

void AudioHost::audioDeviceIOCallbackWithContext(const float* const* /*inputChannelData*/, int /*numInputChannels*/,
                                                 float* const* outputChannelData, int numOutputChannels, int numSamples,
                                                 const juce::AudioIODeviceCallbackContext& /*context*/)
{
    engine_.render(output_, numSamples);
    juce::AudioBuffer<float> deviceOutput(outputChannelData, numOutputChannels, numSamples);
    for (int channel = 0; channel < numOutputChannels; ++channel)
    {
        if (deviceOutput.getWritePointer(channel) == nullptr)
        {
            continue;
        }
        if (channel < output_.getNumChannels())
        {
            deviceOutput.copyFrom(channel, 0, output_, channel, 0, numSamples);
        }
        else
        {
            deviceOutput.clear(channel, 0, numSamples);
        }
    }
}

void AudioHost::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    const auto sampleRate = device->getCurrentSampleRate();
    const auto blockSize = device->getCurrentBufferSizeSamples();
    const double previousRate = sampleRate_.exchange(sampleRate);
    if (sampleRate != previousRate)
    {
        triggerAsyncUpdate(); // aboutToStart may run off the message thread
    }
    engine_.prepare(sampleRate, blockSize);
    output_.setSize(2, blockSize);
}

void AudioHost::audioDeviceStopped()
{
}

void AudioHost::projectChanged(const Project& project)
{
    syncInstruments(project);
}

void AudioHost::handleAsyncUpdate()
{
    if (sampleRateChangeHandler_ != nullptr)
    {
        sampleRateChangeHandler_(sampleRate());
    }
}

void AudioHost::syncInstruments(const Project& project)
{
    const int count = project.channelCount();
    const bool rebuildAll = count != channelCount_;
    for (int channel = 0; channel < Project::maxChannels; ++channel)
    {
        auto& typeAt = instrumentTypes_.at(static_cast<std::size_t>(channel));
        if (channel >= count)
        {
            if (typeAt.has_value())
            {
                engine_.setInstrument(channel, nullptr);
                typeAt.reset();
            }
            continue;
        }

        const auto type = project.channel(channel).instrument();
        if (rebuildAll || typeAt != type)
        {
            engine_.setInstrument(channel, buildInstrument(channel, project.channel(channel)));
            typeAt = type;
        }
    }
    channelCount_ = count;
}

std::unique_ptr<Instrument> AudioHost::buildInstrument(int channelIndex, const Channel& channel) const
{
    if (channel.instrument() != InstrumentType::sampler)
    {
        return createInstrument(channel);
    }
    auto sampler = std::make_unique<SamplerInstrument>();
    sampler->setSample(samples_.at(static_cast<std::size_t>(channelIndex)));
    return sampler;
}
} // namespace beatrix
