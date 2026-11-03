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

    juce::BigInteger getActiveOutputChannels() const override
    {
        return activeOutputs;
    }

    juce::BigInteger getActiveInputChannels() const override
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

// A device type with one fake output device, or none, so the device manager never looks at the real hardware.
class FakeAudioDeviceType final : public juce::AudioIODeviceType
{
public:
    FakeAudioDeviceType(double sampleRate, int blockSize, bool deviceAvailable = true, juce::String openError = {})
        : juce::AudioIODeviceType("Fake"), rate(sampleRate), block(blockSize), available(deviceAvailable),
          error(std::move(openError))
    {
    }

    void scanForDevices() override
    {
    }

    juce::StringArray getDeviceNames(bool wantInputNames = false) const override
    {
        return (available && !wantInputNames) ? juce::StringArray{"Fake output"} : juce::StringArray{};
    }

    int getDefaultDeviceIndex(bool forInput) const override
    {
        return (available && !forInput) ? 0 : -1;
    }

    int getIndexOfDevice(juce::AudioIODevice* /*device*/, bool asInput) const override
    {
        return asInput ? -1 : 0;
    }

    bool hasSeparateInputsAndOutputs() const override
    {
        return true;
    }

    juce::AudioIODevice* createDevice(const juce::String& outputDeviceName,
                                      const juce::String& /*inputDeviceName*/) override
    {
        if (outputDeviceName.isEmpty())
        {
            return nullptr;
        }
        lastDevice = new FakeAudioDevice(rate, block, error);
        return lastDevice;
    }

    FakeAudioDevice* lastDevice = nullptr; // owned by the device manager; valid while the device is open

private:
    double rate;
    int block;
    bool available;
    juce::String error;
};
} // namespace beatrix::test