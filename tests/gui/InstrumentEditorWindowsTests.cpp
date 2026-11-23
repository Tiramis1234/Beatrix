#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/InstrumentEditorWindows.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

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
    main.document().modify([](beatrix::Project& project) { project.channel(2).setName("Hat"); });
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

    // A second click brings the same window back instead of opening another one.
    clickTag(main.channelRack(), 2);
    CHECK(main.instrumentEditors().window(2) == window);
    CHECK(juce::TopLevelWindow::getNumTopLevelWindows() == windowsBefore + 1);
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

    // Switching to the synth makes the editor taller, and the window follows.
    fixture.document.modify([](beatrix::Project& project)
                            { project.channel(0).setInstrument(beatrix::InstrumentType::synth); });
    CHECK(window->getContentComponent()->getHeight() == beatrix::InstrumentEditor::synthHeight);
    CHECK(window->getHeight() > beatrix::InstrumentEditor::synthHeight);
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
    fixture.windows.open(4);

    fixture.document.modify([](beatrix::Project& project) { project.channel(4).setName("Clap"); });

    REQUIRE(fixture.windows.window(4) != nullptr);
    CHECK(fixture.windows.window(4)->getName() == "Clap");
}

TEST_CASE("editor_window_closes_when_its_channel_is_removed")
{
    WindowsFixture fixture;
    fixture.windows.open(6);
    fixture.windows.open(7);

    fixture.document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });

    CHECK(fixture.windows.window(7) == nullptr);
    CHECK(fixture.windows.window(6) != nullptr);
}

TEST_CASE("editor_window_of_a_missing_channel_does_not_open")
{
    WindowsFixture fixture;
    fixture.document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });

    fixture.windows.open(7);
    fixture.windows.open(-1);
    fixture.windows.open(beatrix::Project::maxChannels);

    CHECK(fixture.windows.window(7) == nullptr);
    CHECK(fixture.windows.window(-1) == nullptr);
    CHECK(fixture.windows.window(beatrix::Project::maxChannels) == nullptr);
}
