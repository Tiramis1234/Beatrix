#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MixerStrip.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <vector>

namespace
{
struct MixerFixture
{
    beatrix::ProjectDocument document;
    beatrix::MixerView view{document};
};

juce::String nameOf(beatrix::MixerStrip& strip)
{
    auto* label = dynamic_cast<juce::Label*>(strip.findChildWithID("name"));
    REQUIRE(label != nullptr);
    return label->getText();
}

std::vector<beatrix::MixerStrip*> stripsOf(beatrix::MixerView& view)
{
    std::vector<beatrix::MixerStrip*> strips;
    for (int index = 0; index < view.stripCount(); ++index)
    {
        strips.push_back(&view.strip(index));
    }
    return strips;
}
} // namespace

TEST_CASE("mixer_shows_one_strip_per_channel_plus_master")
{
    beatrix::ProjectDocument document;
    const juce::StringArray names{"Kick", "Snare", "Hat", "Open", "Clap", "Bass", "Lead", "Perc"};
    document.modify(
        [&names](beatrix::Project& project)
        {
            for (int index = 0; index < names.size(); ++index)
            {
                project.channel(index).setName(names[index]);
            }
        });

    beatrix::MixerView view(document);

    REQUIRE(view.stripCount() == 9);
    for (int index = 0; index < names.size(); ++index)
    {
        INFO("strip " << index);
        CHECK(nameOf(view.strip(index)) == names[index]);
    }
    CHECK(nameOf(view.strip(8)) == "Master");
    for (auto* strip : stripsOf(view))
    {
        CHECK(strip->isVisible());
        CHECK(view.isParentOf(strip));
    }
}

TEST_CASE("strips_are_laid_out_left_to_right_with_equal_widths")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    const auto strips = stripsOf(view);
    for (std::size_t index = 0; index < strips.size(); ++index)
    {
        const auto bounds = strips[index]->getBounds();
        INFO("strip " << index);
        CHECK(view.getLocalBounds().contains(bounds));
        CHECK(bounds.getWidth() == strips.front()->getWidth());
        CHECK(bounds.getHeight() == strips.front()->getHeight());
        CHECK(bounds.getY() == strips.front()->getY());
        if (index > 0)
        {
            CHECK(bounds.getX() > strips[index - 1]->getRight()); // a gap between strips
        }
    }
    CHECK(strips.front()->getWidth() > 90);
    CHECK(strips.front()->getHeight() > 250);
}

TEST_CASE("master_strip_has_only_a_volume_fader")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    auto& master = view.strip(8);
    CHECK(master.volumeFader().isVisible());
    CHECK_FALSE(master.panControl().isVisible());
    CHECK_FALSE(master.muteButton().isVisible());
    CHECK_FALSE(master.soloButton().isVisible());

    auto& channel = view.strip(0);
    CHECK(channel.volumeFader().isVisible());
    CHECK(channel.panControl().isVisible());
    CHECK(channel.muteButton().isVisible());
    CHECK(channel.soloButton().isVisible());
}

TEST_CASE("fader_ranges_from_silence_to_plus_six_decibels")
{
    MixerFixture fixture;

    for (auto* strip : stripsOf(fixture.view))
    {
        auto& fader = strip->volumeFader();
        CHECK(fader.getMinimum() == -60.0);
        CHECK(fader.getMaximum() == 6.0);
    }
}

TEST_CASE("fader_shows_its_value_in_decibels")
{
    MixerFixture fixture;
    auto& fader = fixture.view.strip(0).volumeFader();

    CHECK(fader.getTextFromValue(0.0) == "0.0 dB");
    CHECK(fader.getTextFromValue(-3.0) == "-3.0 dB");
    CHECK(fader.getTextFromValue(-6.54) == "-6.5 dB");
    CHECK(fader.getTextFromValue(6.0) == "6.0 dB");
    CHECK(fader.getTextFromValue(-59.9) == "-59.9 dB");
    CHECK(fader.getTextFromValue(-60.0) == juce::String(juce::CharPointer_UTF8("-\xe2\x88\x9e dB")));
}

TEST_CASE("moving_a_fader_sets_the_track_volume")
{
    MixerFixture fixture;

    fixture.view.strip(2).volumeFader().setValue(-3.0, juce::sendNotificationSync);

    const auto& project = fixture.document.project();
    CHECK(project.channel(2).mixer().volumeDb == -3.0F);
    for (const auto index : {0, 1, 3, 4, 5, 6, 7})
    {
        INFO("channel " << index);
        CHECK(project.channel(index).mixer() == beatrix::MixerTrack{});
    }
    CHECK(project.master() == beatrix::MixerTrack{});
}

TEST_CASE("moving_the_master_fader_sets_the_master_volume")
{
    MixerFixture fixture;

    fixture.view.strip(8).volumeFader().setValue(-7.5, juce::sendNotificationSync);

    const auto& project = fixture.document.project();
    CHECK(project.master().volumeDb == -7.5F);
    CHECK(project.master().pan == 0.0F);
    for (int index = 0; index < project.channelCount(); ++index)
    {
        CHECK(project.channel(index).mixer() == beatrix::MixerTrack{});
    }
}

TEST_CASE("fader_at_the_bottom_stores_silence")
{
    MixerFixture fixture;

    fixture.view.strip(0).volumeFader().setValue(-60.0, juce::sendNotificationSync);
    CHECK(fixture.document.project().channel(0).mixer().volumeDb == beatrix::minGainDb);

    fixture.view.strip(0).volumeFader().setValue(6.0, juce::sendNotificationSync);
    CHECK(fixture.document.project().channel(0).mixer().volumeDb == beatrix::maxGainDb);
}

TEST_CASE("double_click_resets_the_fader_to_zero_decibels")
{
    MixerFixture fixture;
    auto& fader = fixture.view.strip(0).volumeFader();

    CHECK(fader.isDoubleClickReturnEnabled());
    CHECK(fader.getDoubleClickReturnValue() == 0.0);
}

TEST_CASE("pan_control_ranges_from_hard_left_to_hard_right")
{
    MixerFixture fixture;
    auto& pan = fixture.view.strip(0).panControl();

    CHECK(pan.getMinimum() == -1.0);
    CHECK(pan.getMaximum() == 1.0);
    CHECK(pan.isDoubleClickReturnEnabled());
    CHECK(pan.getDoubleClickReturnValue() == 0.0);
}

TEST_CASE("moving_the_pan_control_sets_the_track_pan")
{
    MixerFixture fixture;

    fixture.view.strip(4).panControl().setValue(-0.5, juce::sendNotificationSync);

    const auto& project = fixture.document.project();
    CHECK(project.channel(4).mixer().pan == -0.5F);
    CHECK(project.channel(4).mixer().volumeDb == 0.0F);
    for (const auto index : {0, 1, 2, 3, 5, 6, 7})
    {
        INFO("channel " << index);
        CHECK(project.channel(index).mixer() == beatrix::MixerTrack{});
    }
    CHECK(project.master() == beatrix::MixerTrack{});

    fixture.view.strip(4).panControl().setValue(1.0, juce::sendNotificationSync);
    CHECK(fixture.document.project().channel(4).mixer().pan == 1.0F);
}

TEST_CASE("pan_and_volume_edits_keep_each_other")
{
    MixerFixture fixture;

    fixture.view.strip(1).volumeFader().setValue(-9.0, juce::sendNotificationSync);
    fixture.view.strip(1).panControl().setValue(0.25, juce::sendNotificationSync);

    const auto track = fixture.document.project().channel(1).mixer();
    CHECK(track.volumeDb == -9.0F);
    CHECK(track.pan == 0.25F);
}

TEST_CASE("mute_and_solo_buttons_set_the_track_flags")
{
    MixerFixture fixture;
    auto& strip = fixture.view.strip(3);

    strip.muteButton().setToggleState(true, juce::sendNotificationSync);
    CHECK(fixture.document.project().channel(3).mixer().mute);
    CHECK_FALSE(fixture.document.project().channel(3).mixer().solo);

    strip.soloButton().setToggleState(true, juce::sendNotificationSync);
    CHECK(fixture.document.project().channel(3).mixer().mute);
    CHECK(fixture.document.project().channel(3).mixer().solo);

    strip.muteButton().setToggleState(false, juce::sendNotificationSync);
    CHECK_FALSE(fixture.document.project().channel(3).mixer().mute);
    CHECK(fixture.document.project().channel(3).mixer().solo);

    strip.soloButton().setToggleState(false, juce::sendNotificationSync);
    CHECK(fixture.document.project().channel(3).mixer() == beatrix::MixerTrack{});
}

TEST_CASE("mute_and_solo_only_change_their_own_channel")
{
    MixerFixture fixture;

    fixture.view.strip(6).muteButton().setToggleState(true, juce::sendNotificationSync);

    const auto& project = fixture.document.project();
    for (int index = 0; index < project.channelCount(); ++index)
    {
        INFO("channel " << index);
        CHECK(project.channel(index).mixer().mute == (index == 6));
    }
    CHECK_FALSE(project.master().mute);
}

TEST_CASE("mute_and_solo_buttons_are_labelled_and_coloured_like_the_mockup")
{
    MixerFixture fixture;
    auto& strip = fixture.view.strip(0);

    CHECK(strip.muteButton().getButtonText() == "M");
    CHECK(strip.soloButton().getButtonText() == "S");
    CHECK(strip.muteButton().getClickingTogglesState());
    CHECK(strip.soloButton().getClickingTogglesState());
    CHECK(strip.muteButton().findColour(juce::TextButton::buttonOnColourId) == beatrix::colours::accent);
    CHECK(strip.soloButton().findColour(juce::TextButton::buttonOnColourId) == beatrix::colours::cream);
}
