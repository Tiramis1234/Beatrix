#include <beatrix/gui/AudioSettings.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_devices/juce_audio_devices.h>

#include "support/FakeAudioDeviceType.h"

namespace
{
using beatrix::test::FakeAudioDeviceType;

// User settings in a file of their own, which is deleted when the test ends.
struct SettingsFile
{
    juce::TemporaryFile file{".settings"};
    juce::PropertiesFile settings{file.getFile(), juce::PropertiesFile::Options{}};
};

juce::String currentDeviceName(juce::AudioDeviceManager& deviceManager)
{
    auto* device = deviceManager.getCurrentAudioDevice();
    return device == nullptr ? juce::String() : device->getName();
}

// What a user picks in the dialog: the second output at 48 kHz with 256 sample buffers.
void chooseSecondOutput(juce::AudioDeviceManager& deviceManager)
{
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.outputDeviceName = "Fake output B";
    setup.sampleRate = 48000.0;
    setup.bufferSize = 256;
    REQUIRE(deviceManager.setAudioDeviceSetup(setup, true).isEmpty());
}

bool usesSecondOutput(juce::AudioDeviceManager& deviceManager)
{
    auto* device = deviceManager.getCurrentAudioDevice();
    return device != nullptr && device->getName() == "Fake output B" && device->getCurrentSampleRate() == 48000.0 &&
           device->getCurrentBufferSizeSamples() == 256;
}
} // namespace

TEST_CASE("nothing_stored_uses_the_default_device")
{
    SettingsFile file;
    beatrix::AudioSettingsStore store(file.settings);
    juce::AudioDeviceManager deviceManager;
    FakeAudioDeviceType::addTo(deviceManager);

    store.restore(deviceManager);

    CHECK(currentDeviceName(deviceManager) == "Fake output A");
    CHECK(deviceManager.getCurrentAudioDeviceType() == "Fake");
    CHECK(deviceManager.getAudioDeviceSetup().outputChannels.countNumberOfSetBits() == 2);
    CHECK_FALSE(file.settings.containsKey("audioDeviceState"));
}

TEST_CASE("saved_device_setup_is_restored")
{
    SettingsFile file;
    beatrix::AudioSettingsStore store(file.settings);
    {
        juce::AudioDeviceManager deviceManager;
        FakeAudioDeviceType::addTo(deviceManager);
        store.restore(deviceManager);
        chooseSecondOutput(deviceManager);
        store.save(deviceManager);
    }

    juce::AudioDeviceManager deviceManager;
    FakeAudioDeviceType::addTo(deviceManager);
    store.restore(deviceManager);

    CHECK(usesSecondOutput(deviceManager));
}
