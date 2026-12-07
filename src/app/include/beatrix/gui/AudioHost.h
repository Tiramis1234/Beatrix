#pragma once

#include <beatrix/engine/Engine.h>
#include <beatrix/engine/EngineBridge.h>
#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_events/juce_events.h>

#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>

namespace beatrix
{
// Plays the engine through the audio device: the device callback renders a block of the engine into the device's
// output. The constructor does not open a device, so tests can drive the callback with a fake; the app opens the
// default output through deviceManager() (#36 shows its settings).
class AudioHost final : public juce::AudioIODeviceCallback,
                        private ProjectDocument::Listener,
                        private juce::AsyncUpdater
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
    // The rate of the last device start, 44.1 kHz before any; SampleManager loads samples at this rate.
    [[nodiscard]] double sampleRate() const;
    // Gives the channel's sampler a new instrument that plays the sample, which is safe while playing. The sample is
    // kept for the channel and given again whenever its sampler is rebuilt; nullptr leaves the sampler silent. An
    // invalid channel index is ignored.
    void setSample(int channelIndex, const std::shared_ptr<const juce::AudioBuffer<float>>& sample);

    using SampleRateChangeHandler = std::function<void(double newSampleRate)>;

    // The handler is called on the message thread after a device start at a different sample rate than the previous
    // one, with the new rate; SampleManager::reloadAll() resamples the samples for it. Empty ignores the change.
    void setSampleRateChangeHandler(SampleRateChangeHandler handler);

    // Delivers a posted sample rate change now instead of on the next message loop turn.
    void dispatchPendingMessages();

    // Called by the device, from the audio thread (callback) and before the first callback (aboutToStart).
    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData, int numInputChannels,
                                          float* const* outputChannelData, int numOutputChannels, int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

private:
    void projectChanged(const Project& project) override;
    void handleAsyncUpdate() override;
    void syncInstruments(const Project& project);
    [[nodiscard]] std::unique_ptr<Instrument> buildInstrument(int channelIndex, const Channel& channel) const;

    ProjectDocument& document_;
    Engine engine_;
    EngineBridge bridge_;
    juce::AudioBuffer<float> output_; // stereo, one device block; the engine always renders a stereo pair
    int channelCount_ = 0;
    std::array<std::optional<InstrumentType>, Project::maxChannels> instrumentTypes_{};
    std::array<std::shared_ptr<const juce::AudioBuffer<float>>, Project::maxChannels> samples_{};
    SampleRateChangeHandler sampleRateChangeHandler_;
    std::atomic<double> sampleRate_{44100.0}; // written by aboutToStart, which may run off the message thread

    // Declared last, so it is destroyed first and closes the device while everything the callback uses still exists.
    juce::AudioDeviceManager deviceManager_;

    JUCE_LEAK_DETECTOR(AudioHost)
};
} // namespace beatrix
