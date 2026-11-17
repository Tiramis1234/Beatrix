#include <beatrix/gui/AudioSettings.h>

#include <juce_audio_utils/juce_audio_utils.h>

#include <memory>

namespace beatrix
{
namespace
{
constexpr auto stateKey = "audioDeviceState";
constexpr int dialogWidth = 500;
constexpr int dialogHeight = 360;

// The selector with no inputs and one or two outputs, which saves the setup whenever the device manager changes.
class AudioSettingsContent final : public juce::Component, private juce::ChangeListener
{
public:
    AudioSettingsContent(juce::AudioDeviceManager& deviceManager, AudioSettingsStore& store)
        : deviceManager_(deviceManager), store_(store), selector_(deviceManager, 0, 0, 1, 2, false, false, true, false)
    {
        addAndMakeVisible(selector_);
        deviceManager_.addChangeListener(this);
        setSize(dialogWidth, dialogHeight);
    }

    AudioSettingsContent(const AudioSettingsContent&) = delete;
    AudioSettingsContent& operator=(const AudioSettingsContent&) = delete;
    AudioSettingsContent(AudioSettingsContent&&) = delete;
    AudioSettingsContent& operator=(AudioSettingsContent&&) = delete;

    ~AudioSettingsContent() override
    {
        deviceManager_.removeChangeListener(this);
    }

    void resized() override
    {
        selector_.setBounds(getLocalBounds());
    }

private:
    void changeListenerCallback(juce::ChangeBroadcaster* /*source*/) override
    {
        store_.save(deviceManager_);
    }

    juce::AudioDeviceManager& deviceManager_;
    AudioSettingsStore& store_;
    juce::AudioDeviceSelectorComponent selector_;

    JUCE_LEAK_DETECTOR(AudioSettingsContent)
};
} // namespace

AudioSettingsStore::AudioSettingsStore(juce::PropertiesFile& settings) : settings_(settings)
{
}

void AudioSettingsStore::save(const juce::AudioDeviceManager& deviceManager)
{
    // The manager has no state to give while it still uses the default device.
    if (const auto state = deviceManager.createStateXml())
    {
        settings_.setValue(stateKey, state.get());
        settings_.saveIfNeeded();
    }
}

void AudioSettingsStore::restore(juce::AudioDeviceManager& deviceManager)
{
    // Output only, stereo. A stored device that is gone falls back to the default one.
    const auto state = settings_.getXmlValue(stateKey);
    deviceManager.initialise(0, 2, state.get(), true);
}

void showAudioSettingsDialog(juce::AudioDeviceManager& deviceManager, AudioSettingsStore& store)
{
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(new AudioSettingsContent(deviceManager, store));
    options.dialogTitle = "Audio settings";
    options.dialogBackgroundColour =
        juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    options.useNativeTitleBar = false; // a native one needs a window manager, which the headless tests lack
    options.resizable = false;
    options.launchAsync();
}
} // namespace beatrix
