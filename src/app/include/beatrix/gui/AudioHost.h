#pragma once

#include <beatrix/engine/Engine.h>
#include <beatrix/engine/EngineBridge.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_audio_devices/juce_audio_devices.h>

#include <array>
#include <optional>

namespace beatrix
{
// Plays the engine through the audio device: the device callback renders a block of the engine into the device's
// output. The constructor does not open a device, so tests can drive the callback with a fake; the app opens the
// default output through deviceManager() (#36 shows its settings).
class AudioHost final : public juce::AudioIODeviceCallback, private ProjectDocument::Listener
{
public:
    explicit AudioHost(ProjectDocument& document);

    AudioHost(const AudioHost&) = delete;
    AudioHost& operator=(const AudioHost&) = delete;
    AudioHost(AudioHost&&) = delete;
    AudioHost& operator=(AudioHost&&) = delete;
    ~AudioHost() override;

    [[nodiscard]] juce::AudioDeviceManager& deviceManager(); // #36 shows its settings
    [[nodiscard]] Engine& engine();

    // Called by the device, from the audio thread (callback) and before the first callback (aboutToStart).
    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData, int numInputChannels,
                                          float* const* outputChannelData, int numOutputChannels, int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

private:
    void projectChanged(const Project& project) override;
    void syncInstruments(const Project& project);

    ProjectDocument& document_;
    Engine engine_;
    EngineBridge bridge_;
    juce::AudioBuffer<float> output_; // stereo, one device block; the engine always renders a stereo pair
    int channelCount_ = 0;
    std::array<std::optional<InstrumentType>, Project::maxChannels> instrumentTypes_{};

    // Declared last, so it is destroyed first and closes the device while everything the callback uses still exists.
    juce::AudioDeviceManager deviceManager_;

    JUCE_LEAK_DETECTOR(AudioHost)
};
} // namespace beatrix
