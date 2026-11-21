#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/MixerStrip.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include "support/FakeTransport.h"

namespace
{
// The rack is 307 px tall in the main window at its minimum size.
constexpr int rackHeight = 307;
constexpr int renamedChannel = 2;

struct RenameFixture
{
    RenameFixture()
    {
        rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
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

// A real click with the given click count through the label's mouse handlers, so the test needs no window.
juce::MouseEvent mouseEventOn(juce::Label& label, int clickCount)
{
    const auto centre = label.getLocalBounds().getCentre().toFloat();
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent{juce::Desktop::getInstance().getMainMouseSource(),
                            centre,
                            juce::ModifierKeys{},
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
                            clickCount,
                            false};
}

// Label hides its mouse handlers, so the calls go through Component, as the mouse source would.
void doubleClick(juce::Label& label)
{
    static_cast<juce::Component&>(label).mouseDoubleClick(mouseEventOn(label, 2));
}

void singleClick(juce::Label& label)
{
    const auto event = mouseEventOn(label, 1);
    auto& component = static_cast<juce::Component&>(label);
    component.mouseDown(event);
    component.mouseUp(event);
}

// Types into the open editor and confirms it, like pressing Enter or clicking elsewhere.
void typeAndConfirm(juce::Label& label, const juce::String& text)
{
    auto* editor = label.getCurrentTextEditor();
    REQUIRE(editor != nullptr);
    editor->setText(text, false);
    label.hideEditor(false);
}

void rename(juce::Label& label, const juce::String& text)
{
    doubleClick(label);
    typeAndConfirm(label, text);
}

juce::String mixerNameOf(beatrix::MixerStrip& strip)
{
    auto* label = dynamic_cast<juce::Label*>(strip.findChildWithID("name"));
    REQUIRE(label != nullptr);
    return label->getText();
}

// Every channel but the renamed one shows the same name as before, in the model, the rack and the mixer.
void checkOtherChannelsKeepTheirNames(RenameFixture& fixture, const beatrix::Project& before)
{
    for (int channel = 0; channel < before.channelCount(); ++channel)
    {
        if (channel == renamedChannel)
        {
            continue;
        }
        const auto& expected = before.channel(channel).name();
        CHECK(fixture.document.project().channel(channel).name() == expected);
        CHECK(fixture.rack.channelName(channel).getText() == expected);
        CHECK(mixerNameOf(fixture.mixer.strip(channel)) == expected);
    }
}
} // namespace

TEST_CASE("double_click_edits_the_name_in_place")
{
    RenameFixture fixture;
    auto& name = fixture.rack.channelName(renamedChannel);
    const auto original = fixture.document.project().channel(renamedChannel).name();

    singleClick(name);
    CHECK_FALSE(name.isBeingEdited()); // a single click leaves the name alone

    doubleClick(name);

    REQUIRE(name.isBeingEdited());
    auto* editor = name.getCurrentTextEditor();
    REQUIRE(editor != nullptr);
    CHECK(editor->getText() == original);
    CHECK(editor->getParentComponent() == &name); // in place, inside the label
    CHECK(editor->getBounds() == name.getLocalBounds());
}

TEST_CASE("new_name_shows_in_rack_and_mixer")
{
    RenameFixture fixture;
    const auto before = fixture.document.project();
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    rename(fixture.rack.channelName(renamedChannel), "  Kick ");

    CHECK(fixture.document.project().channel(renamedChannel).name() == "Kick"); // trimmed by the model
    CHECK(fixture.rack.channelName(renamedChannel).getText() == "Kick");
    CHECK(mixerNameOf(fixture.mixer.strip(renamedChannel)) == "Kick");
    CHECK(counter.changes == 1); // one write per rename
    checkOtherChannelsKeepTheirNames(fixture, before);

    fixture.document.removeListener(&counter);
}

TEST_CASE("empty_name_is_rejected")
{
    RenameFixture fixture;
    auto& name = fixture.rack.channelName(renamedChannel);
    rename(name, "Kick");
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    for (const auto* empty : {"", "   "})
    {
        rename(name, empty);

        CHECK(fixture.document.project().channel(renamedChannel).name() == "Kick");
        CHECK(name.getText() == "Kick"); // the label shows the old name again
        CHECK(mixerNameOf(fixture.mixer.strip(renamedChannel)) == "Kick");
    }
    CHECK(counter.changes == 0); // a rejected name changes nothing

    fixture.document.removeListener(&counter);
}

TEST_CASE("name_editor_stays_open_when_the_project_changes")
{
    RenameFixture fixture;
    auto& name = fixture.rack.channelName(renamedChannel);
    doubleClick(name);
    auto* editor = name.getCurrentTextEditor();
    REQUIRE(editor != nullptr);
    editor->setText("Snare", false);

    // Another part of the app changes the project while the user is typing.
    fixture.document.modify([](beatrix::Project& project) { project.channel(0).pattern().toggleStep(0); });

    REQUIRE(name.isBeingEdited());
    CHECK(name.getCurrentTextEditor()->getText() == "Snare");

    typeAndConfirm(name, "Snare");
    CHECK(fixture.document.project().channel(renamedChannel).name() == "Snare");
    CHECK(name.getText() == "Snare");
}
