#include <beatrix/gui/AudioSettings.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <memory>

#include "support/FakeAudioDeviceType.h"
#include "support/FakeTransport.h"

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

// The open audio settings dialog, or nullptr. Deleting it closes it, so each test owns the one it opened.
std::unique_ptr<juce::DialogWindow> takeAudioSettingsDialog()
{
    for (int index = 0; index < juce::TopLevelWindow::getNumTopLevelWindows(); ++index)
    {
        auto* dialog = dynamic_cast<juce::DialogWindow*>(juce::TopLevelWindow::getTopLevelWindow(index));
        if (dialog != nullptr && dialog->getName() == "Audio settings")
        {
            return std::unique_ptr<juce::DialogWindow>(dialog);
        }
    }
    return nullptr;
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

TEST_CASE("saving_the_default_device_stores_nothing")
{
    SettingsFile file;
    beatrix::AudioSettingsStore store(file.settings);
    juce::AudioDeviceManager deviceManager;
    FakeAudioDeviceType::addTo(deviceManager);
    store.restore(deviceManager);

    store.save(deviceManager);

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

TEST_CASE("settings_button_opens_the_dialog")
{
    SettingsFile file;
    beatrix::AudioSettingsStore store(file.settings);
    juce::AudioDeviceManager deviceManager;
    FakeAudioDeviceType::addTo(deviceManager);
    store.restore(deviceManager);
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setAudioSettingsHandler([&deviceManager, &store] { beatrix::showAudioSettingsDialog(deviceManager, store); });

    auto* button = dynamic_cast<juce::Button*>(bar.findChildWithID("audioSettings"));
    REQUIRE(button != nullptr);
    button->onClick();

    const auto dialog = takeAudioSettingsDialog();
    REQUIRE(dialog != nullptr);
    CHECK(dialog->isVisible());
    CHECK(dialog->isCurrentlyModal());
    auto* content = dialog->getContentComponent();
    REQUIRE(content != nullptr);
    CHECK(content->getNumChildComponents() == 1);
    CHECK(dynamic_cast<juce::AudioDeviceSelectorComponent*>(content->getChildComponent(0)) != nullptr);
}

TEST_CASE("dialog_has_a_fixed_size_and_the_selector_spans_it")
{
    SettingsFile file;
    beatrix::AudioSettingsStore store(file.settings);
    juce::AudioDeviceManager deviceManager;
    FakeAudioDeviceType::addTo(deviceManager);
    store.restore(deviceManager);

    beatrix::showAudioSettingsDialog(deviceManager, store);
    const auto dialog = takeAudioSettingsDialog();
    REQUIRE(dialog != nullptr);

    CHECK_FALSE(dialog->isUsingNativeTitleBar());
    CHECK_FALSE(dialog->isResizable());
    auto* content = dialog->getContentComponent();
    REQUIRE(content != nullptr);
    REQUIRE(content->getNumChildComponents() == 1);
    // The selector picks its own height to fit its controls, but takes the dialog's width.
    const auto selector = content->getChildComponent(0)->getBounds();
    CHECK(selector.getPosition() == juce::Point<int>());
    CHECK(selector.getWidth() == content->getWidth());
    CHECK(content->getWidth() > 0);
}

TEST_CASE("settings_are_not_written_to_the_project")
{
    SettingsFile file;
    beatrix::AudioSettingsStore store(file.settings);
    juce::AudioDeviceManager deviceManager;
    FakeAudioDeviceType::addTo(deviceManager);
    store.restore(deviceManager);
    beatrix::ProjectDocument document;

    beatrix::showAudioSettingsDialog(deviceManager, store);
    const auto dialog = takeAudioSettingsDialog();
    REQUIRE(dialog != nullptr);
    chooseSecondOutput(deviceManager); // as the selector in the dialog does
    deviceManager.dispatchPendingMessages();

    CHECK(document.project() == beatrix::ProjectDocument().project());
    const auto state = file.settings.getXmlValue("audioDeviceState");
    REQUIRE(state != nullptr);
    CHECK(state->getStringAttribute("audioOutputDeviceName") == "Fake output B");
    CHECK(state->getDoubleAttribute("audioDeviceRate") == 48000.0);
    CHECK(state->getIntAttribute("audioDeviceBufferSize") == 256);
}

TEST_CASE("closed_dialog_stops_saving_the_settings")
{
    SettingsFile file;
    beatrix::AudioSettingsStore store(file.settings);
    juce::AudioDeviceManager deviceManager;
    FakeAudioDeviceType::addTo(deviceManager);
    store.restore(deviceManager);

    beatrix::showAudioSettingsDialog(deviceManager, store);
    takeAudioSettingsDialog().reset();
    chooseSecondOutput(deviceManager);
    deviceManager.dispatchPendingMessages();

    CHECK_FALSE(file.settings.containsKey("audioDeviceState"));
}
