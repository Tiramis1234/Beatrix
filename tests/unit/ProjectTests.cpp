#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

#include <utility>

TEST_CASE("tempo_defaults_to_120_bpm")
{
    CHECK(beatrix::Project().tempo() == 120.0);
}

TEST_CASE("tempo_is_clamped_to_40_and_300_bpm")
{
    beatrix::Project project;

    project.setTempo(39.9);
    CHECK(project.tempo() == 40.0);

    project.setTempo(40.0);
    CHECK(project.tempo() == 40.0);

    project.setTempo(300.0);
    CHECK(project.tempo() == 300.0);

    project.setTempo(300.1);
    CHECK(project.tempo() == 300.0);
}

TEST_CASE("tempo_is_rounded_to_a_tenth_of_a_bpm")
{
    beatrix::Project project;

    project.setTempo(128.04);
    CHECK(project.tempo() == 128.0);

    project.setTempo(128.06);
    CHECK(project.tempo() == 128.1);
}

TEST_CASE("project_starts_with_eight_channels")
{
    const beatrix::Project project;

    CHECK(project.channelCount() == 8);

    beatrix::Channel expected;
    REQUIRE(expected.setName("Channel 8"));
    CHECK(project.channel(7) == expected);
}

TEST_CASE("new_channels_are_named_channel_n")
{
    beatrix::Project project;

    for (int index = 0; index < project.channelCount(); ++index)
    {
        CHECK(project.channel(index).name() == "Channel " + juce::String(index + 1));
    }

    REQUIRE(project.removeChannel(7));
    REQUIRE(project.addChannel());
    CHECK(project.channel(7).name() == "Channel 8");
}

TEST_CASE("added_channel_takes_the_lowest_free_number")
{
    beatrix::Project project;
    REQUIRE(project.removeChannel(0));
    REQUIRE(project.addChannel());

    CHECK(project.channel(0).name() == "Channel 2");
    CHECK(project.channel(7).name() == "Channel 1");
}

TEST_CASE("added_channel_skips_a_number_taken_by_a_renamed_channel")
{
    beatrix::Project project;
    REQUIRE(project.removeChannel(0));
    REQUIRE(project.channel(0).setName("Channel 1"));
    REQUIRE(project.addChannel());

    CHECK(project.channel(7).name() == "Channel 2");
}

TEST_CASE("adding_a_ninth_channel_is_refused")
{
    beatrix::Project project;

    CHECK_FALSE(project.addChannel());
    CHECK(project.channelCount() == 8);

    REQUIRE(project.removeChannel(0));
    CHECK(project.addChannel());
    CHECK(project.channelCount() == 8);
}

TEST_CASE("removing_the_last_channel_is_refused")
{
    beatrix::Project project;

    while (project.channelCount() > 1)
    {
        REQUIRE(project.removeChannel(0));
    }

    CHECK_FALSE(project.removeChannel(0));
    CHECK(project.channelCount() == 1);
}

TEST_CASE("removing_a_channel_at_an_invalid_index_is_refused")
{
    beatrix::Project project;

    CHECK_FALSE(project.removeChannel(-1));
    CHECK_FALSE(project.removeChannel(8));
    CHECK(project.channelCount() == 8);
}

TEST_CASE("removing_a_channel_keeps_the_others_in_order")
{
    beatrix::Project project;
    project.channel(1).pattern().setStep(0, true);
    project.channel(2).pattern().setStep(1, true);

    REQUIRE(project.removeChannel(1));

    CHECK(project.channelCount() == 7);
    CHECK_FALSE(project.channel(1).pattern().isStepOn(0));
    CHECK(project.channel(1).pattern().isStepOn(1));
}

TEST_CASE("copied_projects_compare_equal")
{
    beatrix::Project project;
    project.setTempo(95.5);
    project.channel(3).pattern().setStep(4, true);

    const beatrix::Project copy = project;
    CHECK(copy == project);
    CHECK(std::as_const(copy).channel(3).pattern().isStepOn(4));

    project.channel(3).pattern().toggleStep(4);
    CHECK_FALSE(copy == project);

    beatrix::Project otherTempo = copy;
    otherTempo.setTempo(96.0);
    CHECK_FALSE(otherTempo == copy);

    beatrix::MixerTrack quieter;
    quieter.volumeDb = -6.0F;
    beatrix::Project otherMaster = copy;
    otherMaster.setMaster(quieter);
    CHECK_FALSE(otherMaster == copy);
}
