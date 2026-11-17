#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_data_structures/juce_data_structures.h>

namespace beatrix
{
// Keeps the audio device setup (output device, sample rate, buffer size) in the user settings, not in the project,
// so it stays with the machine.
class AudioSettingsStore
{
public:
    explicit AudioSettingsStore(juce::PropertiesFile& settings);

    void save(const juce::AudioDeviceManager& deviceManager);
    void restore(juce::AudioDeviceManager& deviceManager); // default device if nothing is stored

private:
    juce::PropertiesFile& settings_;

    JUCE_LEAK_DETECTOR(AudioSettingsStore)
};
} // namespace beatrix
