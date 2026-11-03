#include <beatrix/engine/InstrumentFactory.h>
#include <beatrix/gui/AudioHost.h>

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
            engine_.setInstrument(channel, createInstrument(project.channel(channel)));
            typeAt = type;
        }
    }
    channelCount_ = count;
}
} // namespace beatrix
