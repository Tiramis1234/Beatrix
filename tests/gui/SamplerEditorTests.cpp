#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include "support/FakeTransport.h"
#include "support/InMemoryFiles.h"

namespace
{
beatrix::Project projectWithPitch(int channel, float semitones)
{
    beatrix::Project project;
    project.channel(channel).setSampler({.samplePath = "", .gainDb = -3.0F, .pitchSemitones = semitones});
    return project;
}

// A sampler editor of the given channel at the size of the editor window's content.
struct PitchFixture
{
    explicit PitchFixture(int channel = 1) : editor(document, channel, transport, beatrix::test::openerFor({}))
    {
        editor.setSize(900, 500);
    }

    beatrix::ProjectDocument document{projectWithPitch(1, 3.0F)};
    beatrix::test::FakeTransport transport;
    beatrix::SamplerEditor editor;
};

juce::String labelText(juce::Component& card, const juce::String& id)
{
    auto* label = dynamic_cast<juce::Label*>(card.findChildWithID(id));
    REQUIRE(label != nullptr);
    return label->getText();
}
} // namespace

TEST_CASE("pitch_card_writes_the_model")
{
    PitchFixture fixture;

    fixture.editor.pitchCard().slider().setValue(-7.0, juce::sendNotificationSync);

    const auto& sampler = fixture.document.project().channel(1).sampler();
    CHECK(sampler.pitchSemitones == -7.0F);
    CHECK(sampler.gainDb == -3.0F);
    CHECK(fixture.document.project().channel(0).sampler() == beatrix::Project{}.channel(0).sampler());
    CHECK(fixture.editor.pitchCard().valueText() == "-7 st");
}

TEST_CASE("pitch_card_moves_in_whole_semitones")
{
    PitchFixture fixture;

    fixture.editor.pitchCard().slider().setValue(4.4, juce::sendNotificationSync);

    CHECK(fixture.document.project().channel(1).sampler().pitchSemitones == 4.0F);
}

TEST_CASE("pitch_card_spans_two_octaves_each_way")
{
    PitchFixture fixture;
    auto& card = fixture.editor.pitchCard();

    CHECK(card.slider().getMinimum() == -24.0);
    CHECK(card.slider().getMaximum() == 24.0);
    CHECK(labelText(card, "name") == "Pitch");
    CHECK(labelText(card, "minimum") == "-24 st");
    CHECK(labelText(card, "maximum") == "+24 st");
}

TEST_CASE("pitch_card_shows_the_pitch_of_its_channel")
{
    PitchFixture fixture;
    CHECK(fixture.editor.pitchCard().valueText() == "+3 st");

    fixture.document.modify([](beatrix::Project& project)
                            { project.channel(1).setSampler({.samplePath = "", .pitchSemitones = -12.0F}); });

    CHECK(fixture.editor.pitchCard().valueText() == "-12 st");
    CHECK(fixture.document.project().channel(1).sampler().pitchSemitones == -12.0F);
}

TEST_CASE("pitch_card_sits_right_of_the_gain_card")
{
    PitchFixture fixture;

    // The bottom row of 860 px is shared by two cards with a 12 px gap.
    CHECK(fixture.editor.gainCard().getBounds() == juce::Rectangle<int>(20, 384, 424, 96));
    CHECK(fixture.editor.pitchCard().getBounds() == juce::Rectangle<int>(456, 384, 424, 96));
    CHECK(fixture.editor.pitchCard().isVisible());
}

TEST_CASE("pitch_card_ignores_a_removed_channel")
{
    PitchFixture fixture(7);

    fixture.document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });
    const auto before = fixture.document.project();
    fixture.editor.pitchCard().slider().setValue(5.0, juce::sendNotificationSync);

    CHECK(fixture.document.project() == before);
}
