#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/MixerStrip.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdlib>
#include <vector>

#include "support/FakeTransport.h"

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
    CHECK(strips.front()->getX() == 14); // the view's padding
    CHECK(strips.front()->getY() == 14);
    CHECK(view.getHeight() - strips.front()->getBottom() == 14);
    // Only the rounding remainder of the width (less than one pixel per strip) is left over on the right.
    CHECK(view.getWidth() - 14 - strips.back()->getRight() < static_cast<int>(strips.size()));
    CHECK(view.getWidth() - 14 - strips.back()->getRight() >= 0);
    CHECK(strips[1]->getX() - strips[0]->getRight() == 10); // the gap between strips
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

namespace
{
struct ChangeCounter final : beatrix::ProjectDocument::Listener
{
    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++changes;
    }

    int changes = 0;
};

void checkShows(beatrix::MixerStrip& strip, const beatrix::MixerTrack& track)
{
    CHECK(static_cast<float>(strip.volumeFader().getValue()) == track.volumeDb);
    CHECK(static_cast<float>(strip.panControl().getValue()) == track.pan);
    CHECK(strip.muteButton().getToggleState() == track.mute);
    CHECK(strip.soloButton().getToggleState() == track.solo);
}
} // namespace

TEST_CASE("model_change_updates_the_strip_controls")
{
    MixerFixture fixture;
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    fixture.document.modify(
        [](beatrix::Project& project)
        {
            project.channel(1).setMixer({-8.0F, 0.5F, true, true});
            project.channel(1).setName("Snare");
            project.channel(5).setMixer({-1.5F, -1.0F, false, true});
            project.setMaster({-2.0F, 0.0F, false, false});
        });

    CHECK(counter.changes == 1); // updating the controls does not write back to the model
    checkShows(fixture.view.strip(0), beatrix::MixerTrack{});
    checkShows(fixture.view.strip(1), {-8.0F, 0.5F, true, true});
    checkShows(fixture.view.strip(5), {-1.5F, -1.0F, false, true});
    checkShows(fixture.view.strip(8), {-2.0F, 0.0F, false, false});
    CHECK(nameOf(fixture.view.strip(1)) == "Snare");
    CHECK(nameOf(fixture.view.strip(0)) == "Channel 1");
    CHECK(fixture.view.strip(1).volumeFader().getTextFromValue(fixture.view.strip(1).volumeFader().getValue()) ==
          "-8.0 dB");

    fixture.document.modify([](beatrix::Project& project) { project.channel(1).setMixer(beatrix::MixerTrack{}); });
    checkShows(fixture.view.strip(1), beatrix::MixerTrack{});
    CHECK(counter.changes == 2);
    fixture.document.removeListener(&counter);
}

TEST_CASE("controls_show_the_model_when_the_view_opens")
{
    beatrix::ProjectDocument document;
    document.modify(
        [](beatrix::Project& project)
        {
            project.channel(2).setMixer({-4.5F, 0.75F, true, false});
            project.setMaster({3.0F, 0.0F, false, false});
        });

    beatrix::MixerView view(document);

    checkShows(view.strip(2), {-4.5F, 0.75F, true, false});
    checkShows(view.strip(8), {3.0F, 0.0F, false, false});
    checkShows(view.strip(0), beatrix::MixerTrack{});
}

TEST_CASE("a_mixer_edit_shows_in_the_other_controls_of_the_strip")
{
    MixerFixture fixture;
    auto& strip = fixture.view.strip(2);

    strip.volumeFader().setValue(-5.0, juce::sendNotificationSync);
    strip.muteButton().setToggleState(true, juce::sendNotificationSync);

    checkShows(strip, {-5.0F, 0.0F, true, false});
    CHECK(fixture.document.project().channel(2).mixer() == beatrix::MixerTrack{-5.0F, 0.0F, true, false});
}

TEST_CASE("unrelated_project_changes_keep_the_strips")
{
    MixerFixture fixture;
    const auto before = stripsOf(fixture.view);

    fixture.document.modify([](beatrix::Project& project) { project.setTempo(133.0); });

    CHECK(stripsOf(fixture.view) == before);
}

TEST_CASE("removing_and_adding_a_channel_updates_the_strips")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    fixture.document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });

    REQUIRE(view.stripCount() == 8);
    CHECK(nameOf(view.strip(6)) == "Channel 7");
    CHECK(nameOf(view.strip(7)) == "Master");
    CHECK(view.getNumChildComponents() == 8);
    CHECK(view.strip(0).getWidth() > 105); // the remaining strips share the width
    CHECK(view.strip(7).getRight() <= view.getWidth());

    fixture.document.modify([](beatrix::Project& project) { REQUIRE(project.addChannel()); });

    REQUIRE(view.stripCount() == 9);
    CHECK(nameOf(view.strip(7)) == "Channel 8");
    CHECK(nameOf(view.strip(8)) == "Master");
    CHECK(view.getNumChildComponents() == 9);
    CHECK(view.strip(7).isVisible());

    view.strip(7).volumeFader().setValue(-12.0, juce::sendNotificationSync);
    CHECK(fixture.document.project().channel(7).mixer().volumeDb == -12.0F);
}

TEST_CASE("replacing_the_project_updates_the_strips")
{
    MixerFixture fixture;
    beatrix::Project project;
    REQUIRE(project.removeChannel(7));
    REQUIRE(project.removeChannel(6));
    project.channel(0).setMixer({-20.0F, -0.25F, false, true});
    project.setMaster({-1.0F, 0.0F, false, false});

    fixture.document.replace(project);

    REQUIRE(fixture.view.stripCount() == 7);
    checkShows(fixture.view.strip(0), {-20.0F, -0.25F, false, true});
    checkShows(fixture.view.strip(6), {-1.0F, 0.0F, false, false});
}

namespace
{
juce::Component& nameLabelOf(beatrix::MixerStrip& strip)
{
    auto* label = strip.findChildWithID("name");
    REQUIRE(label != nullptr);
    return *label;
}

bool overlap(const juce::Component& first, const juce::Component& second)
{
    return first.getBounds().intersects(second.getBounds());
}
} // namespace

TEST_CASE("channel_strip_stacks_name_pan_buttons_and_fader")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);
    auto& strip = fixture.view.strip(0);
    auto& name = nameLabelOf(strip);
    auto& pan = strip.panControl();
    auto& mute = strip.muteButton();
    auto& solo = strip.soloButton();
    auto& fader = strip.volumeFader();

    CHECK(name.getY() > 0);
    CHECK(pan.getY() >= name.getBottom());
    CHECK(mute.getY() >= pan.getBottom());
    CHECK(solo.getY() == mute.getY());
    CHECK(mute.getRight() < solo.getX()); // M left of S, with a gap
    CHECK(fader.getY() >= mute.getBottom());
    CHECK(fader.getBottom() < strip.getHeight());
    CHECK(fader.getHeight() > 150);
    CHECK_FALSE(overlap(name, pan));
    CHECK_FALSE(overlap(pan, mute));
    CHECK_FALSE(overlap(mute, solo));
    CHECK_FALSE(overlap(solo, fader));
    CHECK_FALSE(overlap(mute, fader));

    for (const auto* component : std::array<const juce::Component*, 3>{&name, &pan, &fader})
    {
        CHECK(strip.getLocalBounds().contains(component->getBounds()));
        CHECK(component->getWidth() > strip.getWidth() / 2);
    }
    // The M and S pair is centred under the pan control.
    CHECK(std::abs((mute.getX() + solo.getRight()) - strip.getWidth()) <= 1);
}

TEST_CASE("master_fader_lines_up_with_the_channel_faders")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);

    auto& channel = fixture.view.strip(0).volumeFader();
    auto& master = fixture.view.strip(8).volumeFader();

    CHECK(master.getY() == channel.getY());
    CHECK(master.getHeight() == channel.getHeight());
    CHECK(master.getWidth() == channel.getWidth());
}

TEST_CASE("controls_have_the_mockup_styles")
{
    MixerFixture fixture;
    auto& strip = fixture.view.strip(0);

    CHECK(strip.volumeFader().getSliderStyle() == juce::Slider::LinearVertical);
    CHECK(strip.volumeFader().getTextBoxPosition() == juce::Slider::TextBoxBelow);
    CHECK_FALSE(strip.volumeFader().isTextBoxEditable()); // the dB value is shown, not typed
    CHECK(strip.panControl().getSliderStyle() == juce::Slider::LinearHorizontal);
    CHECK(strip.panControl().getTextBoxPosition() == juce::Slider::NoTextBox);
    CHECK(static_cast<juce::Label&>(nameLabelOf(strip)).getFont().isBold() == false);
    CHECK(static_cast<juce::Label&>(nameLabelOf(fixture.view.strip(8))).getFont().isBold());
}

TEST_CASE("strip_is_a_rounded_panel_with_an_outline")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);
    auto& strip = fixture.view.strip(0);

    const auto image = strip.createComponentSnapshot(strip.getLocalBounds(), false, 1.0F);

    CHECK(image.getPixelAt(4, strip.getHeight() / 2) == beatrix::colours::panel);
    CHECK(image.getPixelAt(0, strip.getHeight() / 2) == beatrix::colours::line);
    CHECK(image.getPixelAt(strip.getWidth() - 1, strip.getHeight() / 2) == beatrix::colours::line);
    CHECK(image.getPixelAt(strip.getWidth() / 2, 0) == beatrix::colours::line);
    CHECK(image.getPixelAt(0, 0).getAlpha() == 0); // the corner is rounded
}

TEST_CASE("main_window_mixer_shows_the_project_strips")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::MainComponent main(document, transport);
    main.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::minimumHeight);

    auto& mixer = main.mixerView();
    CHECK(mixer.stripCount() == 9);
    for (auto* strip : stripsOf(mixer))
    {
        CHECK(mixer.getLocalBounds().contains(strip->getBounds()));
    }

    mixer.strip(0).volumeFader().setValue(-6.0, juce::sendNotificationSync);
    CHECK(document.project().channel(0).mixer().volumeDb == -6.0F);
}
