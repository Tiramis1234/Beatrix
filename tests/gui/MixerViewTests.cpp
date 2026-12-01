#include <beatrix/engine/Engine.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/LevelMeter.h>
#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/MixerStrip.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <utility>
#include <vector>

#include "../unit/support/FakeInstrument.h"

namespace
{
struct MixerFixture
{
    beatrix::ProjectDocument document;
    beatrix::MixerView view{document};
};

juce::Label& nameLabelOf(beatrix::MixerStrip& strip)
{
    auto* label = dynamic_cast<juce::Label*>(strip.findChildWithID("name"));
    REQUIRE(label != nullptr);
    return *label;
}

juce::String nameOf(beatrix::MixerStrip& strip)
{
    return nameLabelOf(strip).getText();
}

std::vector<beatrix::MixerStrip*> stripsOf(beatrix::MixerView& view)
{
    std::vector<beatrix::MixerStrip*> strips;
    strips.reserve(static_cast<std::size_t>(view.stripCount()));
    for (int index = 0; index < view.stripCount(); ++index)
    {
        strips.push_back(&view.strip(index));
    }
    return strips;
}

std::vector<juce::String> namesOf(beatrix::MixerView& view)
{
    std::vector<juce::String> names;
    names.reserve(static_cast<std::size_t>(view.stripCount()));
    for (auto* strip : stripsOf(view))
    {
        names.push_back(nameOf(*strip));
    }
    return names;
}

void renameChannels(beatrix::ProjectDocument& document, const std::vector<juce::String>& names)
{
    document.modify(
        [&names](beatrix::Project& project)
        {
            for (std::size_t index = 0; index < names.size(); ++index)
            {
                project.channel(static_cast<int>(index)).setName(names[index]);
            }
        });
}

bool allVisibleChildrenOf(const juce::Component& parent, const std::vector<beatrix::MixerStrip*>& strips)
{
    return std::ranges::all_of(strips,
                               [&parent](const auto* strip) { return strip->isVisible() && parent.isParentOf(strip); });
}

bool allEqual(const std::vector<beatrix::MixerStrip*>& strips, int (juce::Component::*get)() const noexcept)
{
    return std::ranges::all_of(strips, [&strips, get](const auto* strip)
                               { return (strip->*get)() == (strips.front()->*get)(); });
}

bool allInside(const juce::Component& parent, const std::vector<beatrix::MixerStrip*>& strips)
{
    return std::ranges::all_of(strips, [&parent](const auto* strip)
                               { return parent.getLocalBounds().contains(strip->getBounds()); });
}

// True when every channel except `edited` (-1: none) still has the default mixer track.
bool otherChannelsAreDefault(const beatrix::Project& project, int edited)
{
    for (int index = 0; index < project.channelCount(); ++index)
    {
        if (index != edited && project.channel(index).mixer() != beatrix::MixerTrack{})
        {
            return false;
        }
    }
    return true;
}

std::vector<int> mutedChannels(const beatrix::Project& project)
{
    std::vector<int> muted;
    for (int index = 0; index < project.channelCount(); ++index)
    {
        if (project.channel(index).mixer().mute)
        {
            muted.push_back(index);
        }
    }
    return muted;
}
// The distance from the right edge of each strip to the left edge of the next one.
std::vector<int> gapsBetween(const std::vector<beatrix::MixerStrip*>& strips)
{
    std::vector<int> gaps;
    gaps.reserve(strips.size());
    for (std::size_t index = 1; index < strips.size(); ++index)
    {
        gaps.push_back(strips[index]->getX() - strips[index - 1]->getRight());
    }
    return gaps;
}
} // namespace

TEST_CASE("mixer_shows_one_strip_per_channel_plus_master")
{
    beatrix::ProjectDocument document;
    const std::vector<juce::String> channelNames{"Kick", "Snare", "Hat", "Open", "Clap", "Bass", "Lead", "Perc"};
    renameChannels(document, channelNames);

    beatrix::MixerView view(document);

    auto expected = channelNames;
    expected.emplace_back("Master");
    CHECK(view.stripCount() == 9);
    CHECK(namesOf(view) == expected); // channel order, master last
    CHECK(allVisibleChildrenOf(view, stripsOf(view)));
}

TEST_CASE("strips_are_laid_out_left_to_right_with_equal_sizes")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    const auto strips = stripsOf(view);
    CHECK(allInside(view, strips));
    CHECK(allEqual(strips, &juce::Component::getWidth));
    CHECK(allEqual(strips, &juce::Component::getHeight));
    CHECK(allEqual(strips, &juce::Component::getY));
    CHECK(gapsBetween(strips) == std::vector<int>(8, 10)); // the same gap between every pair of strips
    CHECK(strips.front()->getWidth() > 90);
    CHECK(strips.front()->getHeight() > 250);
}

TEST_CASE("strips_keep_the_view_padding")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    const auto strips = stripsOf(view);
    const auto rightMargin = view.getWidth() - strips.back()->getRight();
    CHECK(strips.front()->getX() == 14);
    CHECK(strips.front()->getY() == view.title().getBottom()); // the title row sits above the strips
    CHECK(view.getHeight() - strips.front()->getBottom() == 14);
    // Only the rounding remainder of the width (less than one pixel per strip) is left over on the right.
    CHECK(rightMargin - 14 < static_cast<int>(strips.size()));
    CHECK(rightMargin - 14 >= 0);
}

TEST_CASE("mixer_shows_its_title")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    const auto& title = view.title();
    CHECK(title.getText() == "Mixer");
    CHECK(title.getComponentID() == "mixerTitle");
    CHECK(view.findChildWithID("mixerTitle") == &title);
    CHECK(title.isVisible());
    CHECK(title.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::uiFontName);
    CHECK(title.getFont().isBold());
    CHECK(title.getFont().getHeight() == 14.0F);
    CHECK(title.findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(title.getJustificationType() == juce::Justification::centredLeft);
    CHECK(title.getBorderSize() == juce::BorderSize<int>{});
    CHECK(title.getBounds() == juce::Rectangle<int>(14, 0, 1024 - 28, 36)); // top left, in the mockup's 36 px row
}

TEST_CASE("strips_sit_below_the_title")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    const auto& title = view.title();
    for (auto* strip : stripsOf(view))
    {
        CHECK_FALSE(strip->getBounds().intersects(title.getBounds()));
        CHECK(strip->getY() == title.getBottom());
        CHECK(view.getHeight() - strip->getBottom() == 14); // the strips still fill the remaining height
    }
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
    CHECK(otherChannelsAreDefault(project, 2));
    CHECK(project.master() == beatrix::MixerTrack{});
}

TEST_CASE("moving_the_master_fader_sets_the_master_volume")
{
    MixerFixture fixture;

    fixture.view.strip(8).volumeFader().setValue(-7.5, juce::sendNotificationSync);

    const auto& project = fixture.document.project();
    CHECK(project.master().volumeDb == -7.5F);
    CHECK(project.master().pan == 0.0F);
    CHECK(otherChannelsAreDefault(project, -1));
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
    CHECK(otherChannelsAreDefault(project, 4));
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

namespace
{
beatrix::MixerTrack mixerOf(const beatrix::ProjectDocument& document, int channel)
{
    return document.project().channel(channel).mixer();
}
} // namespace

TEST_CASE("mute_and_solo_buttons_set_the_track_flags")
{
    MixerFixture fixture;
    auto& strip = fixture.view.strip(3);

    strip.muteButton().setToggleState(true, juce::sendNotificationSync);
    CHECK(mixerOf(fixture.document, 3) == beatrix::MixerTrack{0.0F, 0.0F, true, false});

    strip.soloButton().setToggleState(true, juce::sendNotificationSync);
    CHECK(mixerOf(fixture.document, 3) == beatrix::MixerTrack{0.0F, 0.0F, true, true});

    strip.muteButton().setToggleState(false, juce::sendNotificationSync);
    CHECK(mixerOf(fixture.document, 3) == beatrix::MixerTrack{0.0F, 0.0F, false, true});

    strip.soloButton().setToggleState(false, juce::sendNotificationSync);
    CHECK(mixerOf(fixture.document, 3) == beatrix::MixerTrack{});
}
TEST_CASE("mute_and_solo_only_change_their_own_channel")
{
    MixerFixture fixture;

    fixture.view.strip(6).muteButton().setToggleState(true, juce::sendNotificationSync);

    const auto& project = fixture.document.project();
    CHECK(mutedChannels(project) == std::vector<int>{6});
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

beatrix::MixerTrack shownBy(beatrix::MixerStrip& strip)
{
    return {static_cast<float>(strip.volumeFader().getValue()), static_cast<float>(strip.panControl().getValue()),
            strip.muteButton().getToggleState(), strip.soloButton().getToggleState()};
}

void checkShows(beatrix::MixerStrip& strip, const beatrix::MixerTrack& track)
{
    CHECK(shownBy(strip) == track);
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
            project.channel(5).setMixer({-1.5F, -1.0F, false, true});
            project.setMaster({-2.0F, 0.0F, false, false});
        });

    CHECK(counter.changes == 1); // updating the controls does not write back to the model
    checkShows(fixture.view.strip(0), beatrix::MixerTrack{});
    checkShows(fixture.view.strip(1), {-8.0F, 0.5F, true, true});
    checkShows(fixture.view.strip(5), {-1.5F, -1.0F, false, true});
    checkShows(fixture.view.strip(8), {-2.0F, 0.0F, false, false});
    fixture.document.removeListener(&counter);
}

TEST_CASE("model_change_updates_the_strip_name_and_fader_text")
{
    MixerFixture fixture;

    fixture.document.modify(
        [](beatrix::Project& project)
        {
            project.channel(1).setMixer({-8.0F, 0.0F, false, false});
            project.channel(1).setName("Snare");
        });

    auto& fader = fixture.view.strip(1).volumeFader();
    CHECK(nameOf(fixture.view.strip(1)) == "Snare");
    CHECK(nameOf(fixture.view.strip(0)) == "Channel 1");
    CHECK(fader.getTextFromValue(fader.getValue()) == "-8.0 dB");
}

TEST_CASE("model_change_back_to_the_defaults_resets_the_controls")
{
    MixerFixture fixture;
    ChangeCounter counter;
    fixture.document.addListener(&counter);
    fixture.document.modify([](beatrix::Project& project) { project.channel(1).setMixer({-8.0F, 0.5F, true, true}); });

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

namespace
{
void removeLastChannel(beatrix::ProjectDocument& document)
{
    document.modify([](beatrix::Project& project) { static_cast<void>(project.removeChannel(7)); });
}

void addChannel(beatrix::ProjectDocument& document)
{
    document.modify([](beatrix::Project& project) { static_cast<void>(project.addChannel()); });
}
} // namespace

TEST_CASE("removing_a_channel_removes_its_strip")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);

    removeLastChannel(fixture.document);

    REQUIRE(view.stripCount() == 8);
    CHECK(nameOf(view.strip(6)) == "Channel 7");
    CHECK(nameOf(view.strip(7)) == "Master");
    CHECK(view.getNumChildComponents() == 9); // the strips and the title
    CHECK(view.isParentOf(&view.title()));
    CHECK(view.strip(0).getWidth() > 105); // the remaining strips share the width
    CHECK(view.strip(7).getRight() <= view.getWidth());
}

TEST_CASE("adding_a_channel_adds_a_strip_before_the_master")
{
    MixerFixture fixture;
    auto& view = fixture.view;
    view.setSize(1024, 380);
    removeLastChannel(fixture.document);

    addChannel(fixture.document);

    REQUIRE(view.stripCount() == 9);
    CHECK(nameOf(view.strip(7)) == "Channel 8");
    CHECK(nameOf(view.strip(8)) == "Master");
    CHECK(view.getNumChildComponents() == 10); // the strips and the title
    CHECK(view.strip(7).isVisible());
}

TEST_CASE("a_strip_added_later_writes_its_own_channel")
{
    MixerFixture fixture;
    removeLastChannel(fixture.document);
    addChannel(fixture.document);

    fixture.view.strip(7).volumeFader().setValue(-12.0, juce::sendNotificationSync);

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
using Components = std::vector<const juce::Component*>;

bool noneOverlap(const Components& components)
{
    for (std::size_t first = 0; first < components.size(); ++first)
    {
        for (std::size_t second = first + 1; second < components.size(); ++second)
        {
            if (components[first]->getBounds().intersects(components[second]->getBounds()))
            {
                return false;
            }
        }
    }
    return true;
}

bool allFitInside(const juce::Component& parent, const Components& components)
{
    return std::ranges::all_of(components, [&parent](const auto* component)
                               { return parent.getLocalBounds().contains(component->getBounds()); });
}

bool allWiderThanHalf(const juce::Component& parent, const Components& components)
{
    return std::ranges::all_of(components, [&parent](const auto* component)
                               { return component->getWidth() > parent.getWidth() / 2; });
}
} // namespace

TEST_CASE("channel_strip_stacks_name_pan_buttons_and_fader")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);
    auto& strip = fixture.view.strip(0);
    auto& name = nameLabelOf(strip);

    CHECK(name.getY() > 0);
    CHECK(strip.panControl().getY() >= name.getBottom());
    CHECK(strip.muteButton().getY() >= strip.panControl().getBottom());
    CHECK(strip.volumeFader().getY() >= strip.muteButton().getBottom());
    CHECK(strip.volumeFader().getBottom() < strip.getHeight());
}

TEST_CASE("mute_and_solo_sit_side_by_side_centred_under_the_pan_control")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);
    auto& strip = fixture.view.strip(0);
    auto& mute = strip.muteButton();
    auto& solo = strip.soloButton();

    CHECK(solo.getY() == mute.getY());
    CHECK(mute.getRight() < solo.getX()); // M left of S, with a gap
    CHECK(std::abs((mute.getX() + solo.getRight()) - strip.getWidth()) <= 1);
}

TEST_CASE("strip_controls_fit_inside_the_strip_without_overlapping")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);
    auto& strip = fixture.view.strip(0);
    const Components all{&nameLabelOf(strip), &strip.panControl(), &strip.muteButton(), &strip.soloButton(),
                         &strip.volumeFader()};
    const Components wide{&nameLabelOf(strip), &strip.panControl(), &strip.volumeFader()};

    CHECK(noneOverlap(all));
    CHECK(allFitInside(strip, all));
    CHECK(allWiderThanHalf(strip, wide));
    CHECK(strip.volumeFader().getHeight() > 150);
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
    CHECK_FALSE(nameLabelOf(strip).getFont().isBold());
    CHECK(nameLabelOf(fixture.view.strip(8)).getFont().isBold());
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
    beatrix::MainComponent main;
    main.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::minimumHeight);

    auto& mixer = main.mixerView();
    CHECK(mixer.stripCount() == 9);
    for (auto* strip : stripsOf(mixer))
    {
        CHECK(mixer.getLocalBounds().contains(strip->getBounds()));
    }

    mixer.strip(0).volumeFader().setValue(-6.0, juce::sendNotificationSync);
    CHECK(main.document().project().channel(0).mixer().volumeDb == -6.0F);
}

namespace
{
using beatrix::test::FakeInstrument;

// A playing engine with fake instruments on channels 0 and 1, a monitor that reads its peaks, and a mixer view that
// listens to the monitor.
struct LevelFixture
{
    LevelFixture()
    {
        engine.prepare(48000.0, 512);
        engine.setInstrument(0, std::make_unique<FakeInstrument>(0.5F));
        engine.setInstrument(1, std::make_unique<FakeInstrument>(0.25F));
        engine.setProject(document.project());
        engine.play();
        view.setSize(1024, 380);
        view.setLevelMonitor(monitor);
    }

    // Renders one block and lets the monitor tell the view.
    void renderAndPoll()
    {
        juce::AudioBuffer<float> buffer(2, 512);
        engine.render(buffer, 512);
        monitor.poll();
    }

    beatrix::ProjectDocument document;
    beatrix::Engine engine;
    beatrix::LevelMonitor monitor{engine};
    beatrix::MixerView view{document};
};

juce::Component& clipLampOf(beatrix::MixerStrip& strip)
{
    auto* lamp = strip.levelMeter().findChildWithID("clip");
    REQUIRE(lamp != nullptr);
    return *lamp;
}

void setMasterVolume(LevelFixture& fixture, float volumeDb)
{
    beatrix::MixerTrack master;
    master.volumeDb = volumeDb;
    fixture.document.modify([master](beatrix::Project& project) { project.setMaster(master); });
    fixture.engine.setProject(fixture.document.project());
}
} // namespace

namespace
{
// True when the strip's meter is visible inside the strip, below the buttons and left of the fader, and tall enough
// to read.
bool meterSitsBeforeTheFader(beatrix::MixerStrip& strip)
{
    auto& meter = strip.levelMeter();
    return meter.isVisible() && strip.getLocalBounds().contains(meter.getBounds()) &&
           meter.getY() >= strip.muteButton().getBottom() && meter.getRight() <= strip.volumeFader().getX() &&
           meter.getBottom() <= strip.volumeFader().getBottom() && meter.getHeight() > 100 && meter.getWidth() > 10;
}
} // namespace

TEST_CASE("strip_has_a_level_meter_between_the_buttons_and_the_value_box")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);

    CHECK(meterSitsBeforeTheFader(fixture.view.strip(0)));
    CHECK(meterSitsBeforeTheFader(fixture.view.strip(8))); // the master
}

TEST_CASE("only_the_master_strip_has_a_clip_lamp")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);

    CHECK(clipLampOf(fixture.view.strip(8)).isVisible());
    CHECK_FALSE(clipLampOf(fixture.view.strip(0)).isVisible());
}

TEST_CASE("the_master_meter_is_pink_and_the_channel_meters_are_cream")
{
    MixerFixture fixture;
    fixture.view.setSize(1024, 380);

    for (const auto& [index, colour] : {std::pair{0, beatrix::colours::cream}, std::pair{8, beatrix::colours::accent}})
    {
        auto& meter = fixture.view.strip(index).levelMeter();
        meter.setPeak({.left = 1.0F, .right = 1.0F});

        const auto image = meter.createComponentSnapshot(meter.getLocalBounds(), false, 1.0F);
        const auto bar = meter.barBounds(0).getCentre();
        CHECK(image.getPixelAt(bar.x, bar.y) == colour);
    }
}

TEST_CASE("meters_follow_the_peaks_of_their_own_channels")
{
    LevelFixture fixture;

    fixture.renderAndPoll();

    auto& view = fixture.view;
    CHECK(view.strip(0).levelMeter().level(0) > view.strip(1).levelMeter().level(0));
    CHECK(view.strip(1).levelMeter().level(1) > 0.0F);
    CHECK(view.strip(2).levelMeter().level(0) == 0.0F);                               // no instrument
    CHECK(view.strip(8).levelMeter().level(0) > view.strip(0).levelMeter().level(0)); // the master sums the channels
}

TEST_CASE("meters_keep_their_channels_when_a_channel_is_removed")
{
    LevelFixture fixture;
    fixture.document.modify([](beatrix::Project& project) { project.removeChannel(7); });
    REQUIRE(fixture.view.stripCount() == 8);

    fixture.renderAndPoll();

    CHECK(fixture.view.strip(0).levelMeter().level(0) > 0.0F);
    CHECK(fixture.view.strip(1).levelMeter().level(0) > 0.0F);
    CHECK(fixture.view.strip(7).levelMeter().level(0) > fixture.view.strip(0).levelMeter().level(0)); // the master
}

TEST_CASE("the_master_clip_lamp_lights_when_the_master_clips_and_a_click_resets_it")
{
    LevelFixture fixture;
    setMasterVolume(fixture, 6.0F);
    fixture.renderAndPoll();
    auto& master = fixture.view.strip(8).levelMeter();
    REQUIRE(master.clipped());
    REQUIRE(fixture.engine.masterClipped());

    auto* lamp = dynamic_cast<juce::Button*>(&clipLampOf(fixture.view.strip(8)));
    REQUIRE(lamp != nullptr);
    lamp->onClick();

    CHECK_FALSE(master.clipped());
    CHECK_FALSE(fixture.engine.masterClipped());
}

TEST_CASE("channel_meters_never_show_the_clip_lamp")
{
    LevelFixture fixture;
    setMasterVolume(fixture, 6.0F);

    fixture.renderAndPoll();

    CHECK_FALSE(fixture.view.strip(0).levelMeter().clipped());
    CHECK_FALSE(fixture.view.strip(1).levelMeter().clipped());
}

TEST_CASE("clicking_the_master_clip_lamp_without_a_monitor_only_clears_the_lamp")
{
    MixerFixture fixture;
    auto& master = fixture.view.strip(8).levelMeter();
    master.setClipped(true);

    auto* lamp = dynamic_cast<juce::Button*>(&clipLampOf(fixture.view.strip(8)));
    REQUIRE(lamp != nullptr);
    lamp->onClick();

    CHECK_FALSE(master.clipped());
}

TEST_CASE("a_mixer_view_that_is_gone_stops_listening")
{
    beatrix::ProjectDocument document;
    beatrix::Engine engine;
    beatrix::LevelMonitor monitor(engine);
    {
        beatrix::MixerView view(document);
        view.setLevelMonitor(monitor);
        monitor.poll();
    }

    monitor.poll(); // would call the destroyed view if it were still registered

    SUCCEED();
}

TEST_CASE("main_window_meters_show_the_engine_levels")
{
    beatrix::MainComponent main;
    main.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::minimumHeight);
    auto& engine = main.audioHost().engine();
    engine.setInstrument(0, std::make_unique<FakeInstrument>(0.5F));
    main.document().modify([](beatrix::Project& project) { project.channel(0).pattern().setStep(0, true); });
    engine.play();

    juce::AudioBuffer<float> buffer(2, 512);
    engine.render(buffer, 512);
    main.levelMonitor().poll();

    CHECK(main.mixerView().strip(0).levelMeter().level(0) > 0.0F);
    CHECK(main.mixerView().strip(8).levelMeter().level(0) > 0.0F);
    CHECK(main.transportBar().masterMeter().level(0) > 0.0F);
}