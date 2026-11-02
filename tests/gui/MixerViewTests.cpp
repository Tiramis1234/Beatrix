#include <beatrix/gui/MixerStrip.h>
#include <beatrix/gui/MixerView.h>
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
