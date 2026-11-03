#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

#include <utility>

namespace beatrix::test
{
// An output device that touches no hardware: it reports the sample rate and block size it is given, and start()
// remembers the callback so a test can call it, as the audio thread would.
class FakeAudioDevice final : public juce::AudioIODevice
{
public:
    FakeAudioDevice(double sampleRate, int blockSize, juce::String openError = {})
        : juce::AudioIODevice("Fake output", "Fake"), rate(sampleRate), block(blockSize), error(std::move(openError))
    {
    }

    juce::StringArray getOutputChannelNames() override
    {
        return {"Left", "Right"};
    }

    juce::StringArray getInputChannelNames() override
    {
        return {};
    }

    juce::Array<double> getAvailableSampleRates() override
    {
        return {rate};
    }

    juce::Array<int> getAvailableBufferSizes() override
    {
        return {block};
    }

    int getDefaultBufferSize() override
    {
        return block;
    }

    juce::String open(const juce::BigInteger& /*inputChannels*/, const juce::BigInteger& outputChannels,
                      double /*sampleRate*/, int /*bufferSizeSamples*/) override
    {
        activeOutputs = outputChannels;
        opened = error.isEmpty();
        return error;
    }

    void close() override
    {
        opened = false;
    }

    bool isOpen() override
    {
        return opened;
    }

    void start(juce::AudioIODeviceCallback* newCallback) override
    {
        callback = newCallback;
        callback->audioDeviceAboutToStart(this);
    }

    void stop() override
    {
        if (callback != nullptr)
        {
            std::exchange(callback, nullptr)->audioDeviceStopped();
        }
    }

    bool isPlaying() override
    {
        return callback != nullptr;
    }

    juce::String getLastError() override
    {
        return {};
    }

    int getCurrentBufferSizeSamples() override
    {
        return block;
    }

    double getCurrentSampleRate() override
    {
        return rate;
    }

    int getCurrentBitDepth() override
    {
        return 32;
    }

    [[nodiscard]] juce::BigInteger getActiveOutputChannels() const override
    {
        return activeOutputs;
    }

    [[nodiscard]] juce::BigInteger getActiveInputChannels() const override
    {
        return {};
    }

    int getOutputLatencyInSamples() override
    {
        return 0;
    }

    int getInputLatencyInSamples() override
    {
        return 0;
    }

    double rate;
    int block;
    juce::String error;
    bool opened = false;
    juce::AudioIODeviceCallback* callback = nullptr; // what the device manager gave to start()
    juce::BigInteger activeOutputs;
};
} // namespace beatrix::test