#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

#include <memory>
#include <utility>

#include "FakeAudioDevice.h"

namespace beatrix::test
{
// A device type "Fake" with two outputs, "Fake output A" (the default) and "Fake output B", that run at 44.1 or
// 48 kHz with 256 or 512 sample buffers. Added to an AudioDeviceManager before its first scan, it is the only type,
// so the manager never touches the system's audio. With an open error, every device fails to open with it.
class FakeAudioDeviceType final : public juce::AudioIODeviceType
{
public:
    explicit FakeAudioDeviceType(juce::String openError = {})
        : juce::AudioIODeviceType("Fake"), error(std::move(openError))
    {
    }

    // A manager with only this type, before anything has scanned the system's device types.
    static void addTo(juce::AudioDeviceManager& deviceManager, juce::String openError = {})
    {
        deviceManager.addAudioDeviceType(std::make_unique<FakeAudioDeviceType>(std::move(openError)));
    }

    void scanForDevices() override
    {
    }

    [[nodiscard]] juce::StringArray getDeviceNames(bool wantInputNames) const override
    {
        if (wantInputNames)
        {
            return {};
        }
        return {"Fake output A", "Fake output B"};
    }

    [[nodiscard]] int getDefaultDeviceIndex(bool /*forInput*/) const override
    {
        return 0;
    }

    [[nodiscard]] int getIndexOfDevice(juce::AudioIODevice* device, bool asInput) const override
    {
        return device == nullptr ? -1 : getDeviceNames(asInput).indexOf(device->getName());
    }

    [[nodiscard]] bool hasSeparateInputsAndOutputs() const override
    {
        return true;
    }

    juce::AudioIODevice* createDevice(const juce::String& outputDeviceName,
                                      const juce::String& /*inputDeviceName*/) override
    {
        if (!getDeviceNames(false).contains(outputDeviceName))
        {
            return nullptr;
        }
        return new FakeAudioDevice(outputDeviceName, {44100.0, 48000.0}, {256, 512}, error);
    }

    juce::String error;
};
} // namespace beatrix::test
