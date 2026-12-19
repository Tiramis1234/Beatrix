#include <beatrix/gui/AudioHost.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/gui/StepCell.h>
#include <beatrix/model/DefaultProject.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Pattern.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <initializer_list>
#include <memory>
#include <vector>

#include "support/FakeAudioDevice.h"
#include "support/FakeTransport.h"

namespace
{
// The rack is 307 px tall in the main window at its minimum size.
constexpr int rackHeight = 307;
constexpr int maxChannels = beatrix::Project::maxChannels;
constexpr int blockSize = 512;

beatrix::Project projectWith(int channels)
{
    beatrix::Project project;
    while (project.channelCount() > channels)
    {
        project.removeChannel(project.channelCount() - 1);
    }
    return project;
}

// A rack and a mixer over one document with the given number of channels.
struct ChannelsFixture
{
    explicit ChannelsFixture(int channels = maxChannels) : document(projectWith(channels))
    {
        rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
        mixer.setSize(beatrix::MainComponent::minimumWidth, 380);
    }

    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::ChannelRack rack{document, transport};
    beatrix::MixerView mixer{document};
};

struct ChangeCounter final : beatrix::ProjectDocument::Listener
{
    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++changes;
    }

    int changes = 0;
};

void click(juce::Button& button)
{
    REQUIRE(button.onClick != nullptr);
    button.onClick();
}

struct MenuEntry
{
    bool found = false;
    bool enabled = false;
    std::function<void()> action;
};

MenuEntry entryOf(const juce::PopupMenu& menu, const juce::String& text)
{
    juce::PopupMenu::MenuItemIterator iterator(menu);
    while (iterator.next())
    {
        const auto& item = iterator.getItem();
        if (item.text == text)
        {
            return {.found = true, .enabled = item.isEnabled, .action = item.action};
        }
    }
    return {};
}

void nameChannels(beatrix::ProjectDocument& document)
{
    document.modify(
        [](beatrix::Project& project)
        {
            for (int channel = 0; channel < project.channelCount(); ++channel)
            {
                project.channel(channel).setName(
                    juce::String::charToString(static_cast<juce::juce_wchar>('A' + channel)));
            }
        });
}

// Turns the given steps on in the given channels, and every other step of those channels off.
void setSteps(beatrix::ProjectDocument& document, std::initializer_list<int> channels, std::initializer_list<int> steps)
{
    document.modify(
        [&channels, &steps](beatrix::Project& project)
        {
            for (const int channel : channels)
            {
                auto& pattern = project.channel(channel).pattern();
                for (int step = 0; step < beatrix::Project::defaultStepCount; ++step)
                {
                    pattern.setStep(step, false);
                }
                for (const int step : steps)
                {
                    pattern.setStep(step, true);
                }
            }
        });
}

beatrix::StepCell& stepCellOf(beatrix::ChannelRack& rack, int channel, int step)
{
    return dynamic_cast<beatrix::StepCell&>(rack.stepCell(channel, step));
}

// The default kit with every step off but the first of channel 1, the snare.
beatrix::Project snareOnlyProject()
{
    auto project = beatrix::createDefaultProject(juce::File(BEATRIX_KIT_DIR));
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        for (int step = 0; step < beatrix::Project::defaultStepCount; ++step)
        {
            project.channel(channel).pattern().setStep(step, false);
        }
    }
    project.channel(1).pattern().setStep(0, true);
    return project;
}

// The first block that the main window renders for the project once its samples are loaded, left channel.
juce::AudioBuffer<float> firstBlock(beatrix::MainComponent& main, const beatrix::Project& project)
{
    beatrix::test::FakeAudioDevice device(44100.0, blockSize);
    main.audioHost().audioDeviceAboutToStart(&device);
    main.document().replace(project);
    main.sampleManager().finishPendingLoads();
    main.audioHost().engine().play();
    juce::AudioBuffer<float> output(2, blockSize);
    main.audioHost().audioDeviceIOCallbackWithContext(nullptr, 0, output.getArrayOfWritePointers(), 2, blockSize, {});
    return output;
}

bool sameLeftChannel(const juce::AudioBuffer<float>& first, const juce::AudioBuffer<float>& second)
{
    for (int sample = 0; sample < blockSize; ++sample)
    {
        if (first.getSample(0, sample) != second.getSample(0, sample))
        {
            return false;
        }
    }
    return true;
}

juce::MouseEvent mouseEventOn(juce::Label& label, juce::ModifierKeys modifiers)
{
    const auto centre = label.getLocalBounds().getCentre().toFloat();
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent{juce::Desktop::getInstance().getMainMouseSource(),
                            centre,
                            modifiers,
                            1.0F,
                            0.0F,
                            0.0F,
                            0.0F,
                            0.0F,
                            &label,
                            &label,
                            now,
                            centre,
                            now,
                            1,
                            false};
}

// Label hides its mouse handler, so the call goes through Component, as the mouse source would.
void pressMouse(juce::Label& label, juce::ModifierKeys modifiers)
{
    static_cast<juce::Component&>(label).mouseDown(mouseEventOn(label, modifiers));
}
} // namespace

TEST_CASE("add_button_adds_a_channel")
{
    ChannelsFixture fixture(3);
    auto& button = fixture.rack.addChannelButton();
    REQUIRE(fixture.document.project().channelCount() == 3);

    click(button);

    const auto& project = fixture.document.project();
    REQUIRE(project.channelCount() == 4);
    CHECK(project.channel(3).instrument() == beatrix::InstrumentType::sampler);
    CHECK(project.channel(3).name() == "Channel 4");
    CHECK(project.channel(3).pattern() == beatrix::Pattern{});
    CHECK(fixture.rack.channelName(3).getText() == "Channel 4"); // the rack shows the new row
    CHECK(fixture.rack.stepCell(3, 15).isVisible());
}

TEST_CASE("add_button_is_a_button_with_the_add_channel_id_and_label")
{
    ChannelsFixture fixture(3);
    auto& button = fixture.rack.addChannelButton();

    CHECK(button.getComponentID() == "addChannel");
    CHECK(button.getButtonText() == "+ Add channel");
    CHECK(button.isVisible());
    CHECK(fixture.rack.isParentOf(&button));
    CHECK(button.isEnabled());
}

TEST_CASE("add_button_is_disabled_at_eight_channels")
{
    ChannelsFixture fixture(maxChannels - 1);
    auto& button = fixture.rack.addChannelButton();
    REQUIRE(button.isEnabled());

    click(button);

    CHECK(fixture.document.project().channelCount() == maxChannels);
    CHECK_FALSE(button.isEnabled());
}

TEST_CASE("add_button_stays_disabled_and_changes_nothing_at_eight_channels")
{
    ChannelsFixture fixture;
    auto& button = fixture.rack.addChannelButton();
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    CHECK_FALSE(button.isEnabled());
    click(button);

    CHECK(fixture.document.project().channelCount() == maxChannels);
    CHECK(counter.changes == 0);
    fixture.document.removeListener(&counter);
}

TEST_CASE("add_button_is_enabled_again_after_a_channel_is_removed")
{
    ChannelsFixture fixture;
    auto& button = fixture.rack.addChannelButton();
    REQUIRE_FALSE(button.isEnabled());

    fixture.rack.removeChannel(0);

    CHECK(button.isEnabled());
}

TEST_CASE("add_button_follows_a_project_that_replaces_the_document")
{
    ChannelsFixture fixture(2);
    auto& button = fixture.rack.addChannelButton();

    fixture.document.replace(projectWith(maxChannels));
    CHECK_FALSE(button.isEnabled());

    fixture.document.replace(projectWith(5));
    CHECK(button.isEnabled());
}

// True when the Add channel button is inside the rack, under the last row, in the label column and tall enough to
// click.
bool buttonSitsUnderTheLastRow(int channels)
{
    ChannelsFixture fixture(channels);
    const auto button = fixture.rack.addChannelButton().getBounds();
    const auto lastCell = fixture.rack.stepCell(channels - 1, 0).getBounds();
    return fixture.rack.getLocalBounds().contains(button) && button.getY() >= lastCell.getBottom() &&
           button.getX() >= 20                                        // inside the rack's side padding
           && button.getRight() <= fixture.rack.stepCell(0, 0).getX() // left of the cells
           && button.getHeight() >= 20;
}

TEST_CASE("add_button_sits_under_the_last_row_at_any_channel_count")
{
    CHECK(buttonSitsUnderTheLastRow(1));
    CHECK(buttonSitsUnderTheLastRow(3));
    CHECK(buttonSitsUnderTheLastRow(maxChannels));
}

// The bounds of every step cell of the rack, row by row.
std::vector<juce::Rectangle<int>> cellBoundsOf(beatrix::ChannelRack& rack, int rows)
{
    std::vector<juce::Rectangle<int>> bounds;
    bounds.reserve(static_cast<std::size_t>(rows) * static_cast<std::size_t>(beatrix::Project::defaultStepCount));
    for (int channel = 0; channel < rows; ++channel)
    {
        for (int step = 0; step < beatrix::Project::defaultStepCount; ++step)
        {
            bounds.push_back(rack.stepCell(channel, step).getBounds());
        }
    }
    return bounds;
}

TEST_CASE("a_rack_with_room_for_only_the_header_and_the_footer_leaves_the_layout_unchanged")
{
    ChannelsFixture fixture;
    const auto cellsBefore = cellBoundsOf(fixture.rack, maxChannels);
    const auto buttonBefore = fixture.rack.addChannelButton().getBounds();

    fixture.rack.setSize(beatrix::MainComponent::minimumWidth, 44 + 28); // the header and the footer, no row

    CHECK(cellBoundsOf(fixture.rack, maxChannels) == cellsBefore);
    CHECK(fixture.rack.addChannelButton().getBounds() == buttonBefore);
}
TEST_CASE("remove_deletes_that_channel")
{
    ChannelsFixture fixture;
    nameChannels(fixture.document);

    fixture.rack.removeChannel(1);

    const auto& project = fixture.document.project();
    REQUIRE(project.channelCount() == maxChannels - 1);
    CHECK(project.channel(0).name() == "A");
    CHECK(project.channel(1).name() == "C"); // the channels after it moved up
    CHECK(project.channel(6).name() == "H");
    CHECK(fixture.rack.channelName(1).getText() == "C");
    CHECK(fixture.rack.channelName(6).getText() == "H");
}

TEST_CASE("last_channel_cannot_be_removed")
{
    ChannelsFixture fixture(1);
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    fixture.rack.removeChannel(0);

    CHECK(fixture.document.project().channelCount() == 1);
    CHECK(counter.changes == 0);
    CHECK_FALSE(entryOf(fixture.rack.channelMenu(0), "Remove channel").enabled);
    fixture.document.removeListener(&counter);
}

TEST_CASE("remove_ignores_invalid_indices")
{
    ChannelsFixture fixture;
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    fixture.rack.removeChannel(-1);
    fixture.rack.removeChannel(maxChannels);

    CHECK(fixture.document.project().channelCount() == maxChannels);
    CHECK(counter.changes == 0);
    fixture.document.removeListener(&counter);
}

TEST_CASE("channel_menu_offers_remove_channel")
{
    ChannelsFixture fixture;
    nameChannels(fixture.document);

    const auto entry = entryOf(fixture.rack.channelMenu(2), "Remove channel");
    REQUIRE(entry.found);
    CHECK(entry.enabled);
    entry.action();

    REQUIRE(fixture.document.project().channelCount() == maxChannels - 1);
    CHECK(fixture.document.project().channel(2).name() == "D"); // channel C is gone
}

TEST_CASE("channel_menu_removes_the_channel_it_was_opened_for")
{
    ChannelsFixture fixture;
    nameChannels(fixture.document);
    const auto menuOfThird = fixture.rack.channelMenu(2);
    const auto menuOfFirst = fixture.rack.channelMenu(0);

    entryOf(menuOfFirst, "Remove channel").action();

    CHECK(fixture.document.project().channel(0).name() == "B");
    CHECK(fixture.document.project().channelCount() == maxChannels - 1);
    CHECK(entryOf(menuOfThird, "Remove channel").found);
}

TEST_CASE("channel_menu_disables_remove_channel_for_the_last_channel")
{
    ChannelsFixture fixture(2);
    CHECK(entryOf(fixture.rack.channelMenu(1), "Remove channel").enabled);

    fixture.rack.removeChannel(1);

    const auto entry = entryOf(fixture.rack.channelMenu(0), "Remove channel");
    REQUIRE(entry.found);
    CHECK_FALSE(entry.enabled);
}

TEST_CASE("channel_menu_has_clear_steps_and_remove_channel")
{
    ChannelsFixture fixture;
    const auto menu = fixture.rack.channelMenu(0); // the iterator keeps a reference, so the menu must outlive it
    juce::StringArray items;

    juce::PopupMenu::MenuItemIterator iterator(menu);
    while (iterator.next())
    {
        items.add(iterator.getItem().text);
    }

    CHECK(items == juce::StringArray{"Clear steps", "Remove channel"});
}

TEST_CASE("a_menu_that_outlives_the_rack_does_nothing")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    auto rack = std::make_unique<beatrix::ChannelRack>(document, transport);
    const auto entry = entryOf(rack->channelMenu(0), "Remove channel");
    rack.reset();

    entry.action(); // the open menu calls back after the rack is gone

    CHECK(document.project().channelCount() == maxChannels);
}

TEST_CASE("clear_steps_empties_only_that_channel")
{
    ChannelsFixture fixture;
    setSteps(fixture.document, {1, 2}, {0, 5, beatrix::Project::defaultStepCount - 1});
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    const auto entry = entryOf(fixture.rack.channelMenu(1), "Clear steps");
    REQUIRE(entry.found);
    CHECK(entry.enabled);
    entry.action();

    const auto& project = fixture.document.project();
    CHECK(project.channel(1).pattern() == beatrix::Pattern{});
    CHECK(project.channel(2).pattern().isStepOn(0));
    CHECK(project.channel(2).pattern().isStepOn(5));
    CHECK(project.channel(2).pattern().isStepOn(beatrix::Project::defaultStepCount - 1));
    CHECK(counter.changes == 1);
    CHECK_FALSE(stepCellOf(fixture.rack, 1, 5).isStepOn()); // the rack shows the cleared row
    CHECK(stepCellOf(fixture.rack, 2, 5).isStepOn());
    fixture.document.removeListener(&counter);
}

TEST_CASE("clear_steps_is_enabled_for_the_last_channel_left")
{
    ChannelsFixture fixture(1);
    setSteps(fixture.document, {0}, {3});

    const auto entry = entryOf(fixture.rack.channelMenu(0), "Clear steps");
    REQUIRE(entry.found);
    CHECK(entry.enabled);
    entry.action();

    CHECK(fixture.document.project().channel(0).pattern() == beatrix::Pattern{});
}

TEST_CASE("clearing_an_empty_channel_does_not_notify")
{
    ChannelsFixture fixture;
    setSteps(fixture.document, {2}, {4});
    setSteps(fixture.document, {3}, {});
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    fixture.rack.clearChannelSteps(3);

    CHECK(counter.changes == 0);
    CHECK(fixture.document.project().channel(2).pattern().isStepOn(4));
    fixture.document.removeListener(&counter);
}

TEST_CASE("invalid_channel_is_ignored")
{
    ChannelsFixture fixture;
    setSteps(fixture.document, {0, maxChannels - 1}, {2});
    const auto before = fixture.document.project();
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    fixture.rack.clearChannelSteps(-1);
    fixture.rack.clearChannelSteps(maxChannels);

    CHECK(counter.changes == 0);
    CHECK(fixture.document.project() == before);
    fixture.document.removeListener(&counter);
}

TEST_CASE("a_clear_steps_item_that_outlives_the_rack_does_nothing")
{
    beatrix::ProjectDocument document;
    setSteps(document, {0}, {1});
    beatrix::test::FakeTransport transport;
    auto rack = std::make_unique<beatrix::ChannelRack>(document, transport);
    const auto entry = entryOf(rack->channelMenu(0), "Clear steps");
    rack.reset();

    entry.action(); // the open menu calls back after the rack is gone

    CHECK(document.project().channel(0).pattern().isStepOn(1));
}

TEST_CASE("right_click_on_a_channel_name_opens_the_menu")
{
    ChannelsFixture fixture;
    // A menu is a window on the desktop. Windows of earlier menus are destroyed later by the message loop, so count.
    const int windowsBefore = juce::Desktop::getInstance().getNumComponents();

    pressMouse(fixture.rack.channelName(2), juce::ModifierKeys::rightButtonModifier);

    CHECK(juce::Desktop::getInstance().getNumComponents() > windowsBefore);
    juce::PopupMenu::dismissAllActiveMenus();
}

TEST_CASE("left_click_on_a_channel_name_does_not_open_the_menu")
{
    ChannelsFixture fixture;
    const int windowsBefore = juce::Desktop::getInstance().getNumComponents();

    pressMouse(fixture.rack.channelName(2), juce::ModifierKeys::leftButtonModifier);

    CHECK(juce::Desktop::getInstance().getNumComponents() == windowsBefore);
}

TEST_CASE("mixer_follows_added_and_removed_channels")
{
    ChannelsFixture fixture(3);
    REQUIRE(fixture.mixer.stripCount() == 4); // three channels and the master

    click(fixture.rack.addChannelButton());
    CHECK(fixture.mixer.stripCount() == 5);

    entryOf(fixture.rack.channelMenu(0), "Remove channel").action();
    entryOf(fixture.rack.channelMenu(0), "Remove channel").action();
    CHECK(fixture.mixer.stripCount() == 3);
    CHECK(fixture.mixer.strip(2).isVisible()); // the master strip is still last
}

TEST_CASE("main_window_adds_and_removes_channels_in_the_rack_and_the_mixer")
{
    beatrix::MainComponent main;
    main.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::minimumHeight);
    REQUIRE(main.mixerView().stripCount() == maxChannels + 1);

    main.channelRack().removeChannel(maxChannels - 1);
    CHECK(main.mixerView().stripCount() == maxChannels);
    CHECK(main.document().project().channelCount() == maxChannels - 1);
    CHECK(main.channelRack().addChannelButton().isEnabled());

    click(main.channelRack().addChannelButton());
    CHECK(main.mixerView().stripCount() == maxChannels + 1);
    CHECK(main.document().project().channel(maxChannels - 1).instrument() == beatrix::InstrumentType::sampler);
    CHECK_FALSE(main.channelRack().addChannelButton().isEnabled());
}

TEST_CASE("removing_a_channel_moves_the_next_channels_sound_up")
{
    const auto project = snareOnlyProject();
    beatrix::MainComponent main;
    beatrix::test::FakeAudioDevice device(44100.0, blockSize);
    main.audioHost().audioDeviceAboutToStart(&device);
    main.document().replace(project);
    main.sampleManager().finishPendingLoads();

    main.channelRack().removeChannel(0); // the kick goes and the snare becomes the first channel
    main.sampleManager().finishPendingLoads();
    main.audioHost().engine().play();
    juce::AudioBuffer<float> output(2, blockSize);
    main.audioHost().audioDeviceIOCallbackWithContext(nullptr, 0, output.getArrayOfWritePointers(), 2, blockSize, {});

    auto expectedProject = project;
    expectedProject.removeChannel(0);
    beatrix::MainComponent reference;
    const auto expected = firstBlock(reference, expectedProject);
    CHECK(output.getMagnitude(0, 0, blockSize) > 0.1F); // the snare still plays
    CHECK(sameLeftChannel(output, expected));           // exactly as if the project had been built without the kick
}