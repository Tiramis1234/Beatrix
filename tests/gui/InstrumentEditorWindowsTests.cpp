#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/InstrumentEditorWindows.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdlib>

#include "support/FakeTransport.h"

namespace
{
beatrix::InstrumentEditor* editorIn(juce::DocumentWindow* window)
{
    return window == nullptr ? nullptr : dynamic_cast<beatrix::InstrumentEditor*>(window->getContentComponent());
}

void clickTag(beatrix::ChannelRack& rack, int channel)
{
    auto* tag = dynamic_cast<juce::Button*>(&rack.instrumentTag(channel));
    REQUIRE(tag != nullptr);
    REQUIRE(tag->onClick != nullptr);
    tag->onClick();
}

void rename(beatrix::ProjectDocument& document, int channel, const juce::String& name)
{
    document.modify([channel, &name](beatrix::Project& project) { project.channel(channel).setName(name); });
}

void makeSynth(beatrix::ProjectDocument& document, int channel)
{
    document.modify([channel](beatrix::Project& project)
                    { project.channel(channel).setInstrument(beatrix::InstrumentType::synth); });
}

void removeLastChannel(beatrix::ProjectDocument& document)
{
    document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(project.channelCount() - 1)); });
}

// The window the desktop shows in front of the others.
juce::Component* frontWindow()
{
    auto& desktop = juce::Desktop::getInstance();
    return desktop.getComponent(desktop.getNumComponents() - 1);
}

struct WindowsFixture
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditorWindows windows{document, transport};
};
} // namespace

TEST_CASE("clicking_the_instrument_tag_opens_the_editor")
{
    beatrix::MainComponent main;
    rename(main.document(), 2, "Hat");
    const int windowsBefore = juce::TopLevelWindow::getNumTopLevelWindows();

    clickTag(main.channelRack(), 2);

    auto* window = main.instrumentEditors().window(2);
    REQUIRE(window != nullptr);
    CHECK(window->isVisible());
    CHECK(window->getName() == "Hat");
    REQUIRE(editorIn(window) != nullptr);
    CHECK(editorIn(window)->channelIndex() == 2);
    CHECK(juce::TopLevelWindow::getNumTopLevelWindows() == windowsBefore + 1);
    CHECK(main.instrumentEditors().window(1) == nullptr);
}

TEST_CASE("clicking_the_tag_again_keeps_one_window")
{
    beatrix::MainComponent main;
    clickTag(main.channelRack(), 2);
    auto* window = main.instrumentEditors().window(2);
    const int windowsAfterFirst = juce::TopLevelWindow::getNumTopLevelWindows();

    clickTag(main.channelRack(), 2);

    CHECK(main.instrumentEditors().window(2) == window);
    CHECK(juce::TopLevelWindow::getNumTopLevelWindows() == windowsAfterFirst);
}

TEST_CASE("editor_window_fits_its_editor")
{
    WindowsFixture fixture;

    fixture.windows.open(0);

    auto* window = fixture.windows.window(0);
    REQUIRE(window != nullptr);
    CHECK(window->getContentComponent()->getWidth() == beatrix::InstrumentEditor::editorWidth);
    CHECK(window->getContentComponent()->getHeight() == beatrix::InstrumentEditor::samplerHeight);
    CHECK_FALSE(window->isResizable());
    CHECK(window->getHeight() > beatrix::InstrumentEditor::samplerHeight); // plus the title bar
}

TEST_CASE("editor_window_follows_a_type_change")
{
    WindowsFixture fixture;
    fixture.windows.open(0);
    auto* window = fixture.windows.window(0);
    REQUIRE(window != nullptr);

    makeSynth(fixture.document, 0);

    CHECK(window->getContentComponent()->getHeight() == beatrix::InstrumentEditor::synthHeight);
    CHECK(window->getHeight() > beatrix::InstrumentEditor::synthHeight);
}

TEST_CASE("editor_window_opens_in_the_middle_of_the_screen")
{
    WindowsFixture fixture;

    fixture.windows.open(5);

    auto* window = fixture.windows.window(5);
    REQUIRE(window != nullptr);
    // The area of the monitor the window is on, without task bars, which is where JUCE centres a window.
    const auto centre = window->getScreenBounds().getCentre();
    const auto screenCentre = window->getParentMonitorArea().getCentre();
    CHECK(std::abs(centre.x - screenCentre.x) <= 1);
    CHECK(std::abs(centre.y - screenCentre.y) <= 1);
}

TEST_CASE("opening_an_open_editor_brings_it_to_the_front")
{
    WindowsFixture fixture;
    fixture.windows.open(3);
    fixture.windows.open(4);
    REQUIRE(frontWindow() == fixture.windows.window(4));

    fixture.windows.open(3);

    CHECK(frontWindow() == fixture.windows.window(3));
}

TEST_CASE("closing_the_editor_window_hides_it_until_opened_again")
{
    WindowsFixture fixture;
    fixture.windows.open(3);
    auto* window = fixture.windows.window(3);
    REQUIRE(window != nullptr);

    window->closeButtonPressed();
    CHECK_FALSE(window->isVisible());
    CHECK(fixture.windows.window(3) == window);

    fixture.windows.open(3);
    CHECK(window->isVisible());
}

TEST_CASE("editor_window_title_follows_the_channel_name")
{
    WindowsFixture fixture;
    fixture.windows.open(0);
    fixture.windows.open(4);

    rename(fixture.document, 0, "Kick");
    rename(fixture.document, 4, "Clap");

    REQUIRE(fixture.windows.window(0) != nullptr);
    REQUIRE(fixture.windows.window(4) != nullptr);
    CHECK(fixture.windows.window(0)->getName() == "Kick");
    CHECK(fixture.windows.window(4)->getName() == "Clap");
}

TEST_CASE("editor_window_closes_when_its_channel_is_removed")
{
    WindowsFixture fixture;
    fixture.windows.open(6);
    fixture.windows.open(7);

    removeLastChannel(fixture.document);

    CHECK(fixture.windows.window(7) == nullptr);
    CHECK(fixture.windows.window(6) != nullptr);
}

TEST_CASE("editor_window_of_a_missing_channel_does_not_open")
{
    WindowsFixture fixture;
    removeLastChannel(fixture.document);

    fixture.windows.open(7);
    fixture.windows.open(-1);
    fixture.windows.open(beatrix::Project::maxChannels);

    CHECK(fixture.windows.window(7) == nullptr);
    CHECK(fixture.windows.window(-1) == nullptr);
    CHECK(fixture.windows.window(beatrix::Project::maxChannels) == nullptr);
}
