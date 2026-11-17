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

    AudioSettingsStore(const AudioSettingsStore&) = delete;
    AudioSettingsStore& operator=(const AudioSettingsStore&) = delete;
    AudioSettingsStore(AudioSettingsStore&&) = delete;
    AudioSettingsStore& operator=(AudioSettingsStore&&) = delete;
    ~AudioSettingsStore() = default;

    void save(const juce::AudioDeviceManager& deviceManager);
    void restore(juce::AudioDeviceManager& deviceManager); // default device if nothing is stored

private:
    juce::PropertiesFile& settings_;

    JUCE_LEAK_DETECTOR(AudioSettingsStore)
};

// Opens a modal dialog for the output device, sample rate and buffer size. Every change is saved to the store while
// the dialog is open, so the device manager and the store must outlive it.
void showAudioSettingsDialog(juce::AudioDeviceManager& deviceManager, AudioSettingsStore& store);
} // namespace beatrix
