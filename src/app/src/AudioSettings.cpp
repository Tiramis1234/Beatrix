#include <beatrix/gui/AudioSettings.h>

namespace beatrix
{
namespace
{
constexpr auto stateKey = "audioDeviceState";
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
} // namespace beatrix
