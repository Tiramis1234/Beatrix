#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

#include <utility>

namespace beatrix::test
{
// An output device that touches no hardware: it reports the sample rate and block size it is given, and start()
// remembers the callback so a test can call it, as the audio thread would. A device with several rates and buffer
// sizes runs at the ones open() asks for, as long as it offers them.
class FakeAudioDevice final : public juce::AudioIODevice
{
public:
    FakeAudioDevice(double sampleRate, int blockSize, juce::String openError = {})
        : FakeAudioDevice("Fake output", {sampleRate}, {blockSize}, std::move(openError))
    {
    }

    FakeAudioDevice(const juce::String& deviceName, juce::Array<double> availableRates,
                    juce::Array<int> availableBufferSizes, juce::String openError = {})
        : juce::AudioIODevice(deviceName, "Fake"), rate(availableRates.getFirst()),
          block(availableBufferSizes.getFirst()), error(std::move(openError)), rates(std::move(availableRates)),
          bufferSizes(std::move(availableBufferSizes))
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
        return rates;
    }

    juce::Array<int> getAvailableBufferSizes() override
    {
        return bufferSizes;
    }

    int getDefaultBufferSize() override
    {
        return block;
    }

    juce::String open(const juce::BigInteger& /*inputChannels*/, const juce::BigInteger& outputChannels,
                      double sampleRate, int bufferSizeSamples) override
    {
        if (rates.contains(sampleRate))
        {
            rate = sampleRate;
        }
        if (bufferSizes.contains(bufferSizeSamples))
        {
            block = bufferSizeSamples;
        }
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
    juce::Array<double> rates;
    juce::Array<int> bufferSizes;
};
} // namespace beatrix::test