#include <beatrix/model/MixerRules.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>

namespace
{
void setMute(beatrix::Project& project, int channel, bool on)
{
    beatrix::MixerTrack track = project.channel(channel).mixer();
    track.mute = on;
    project.channel(channel).setMixer(track);
}

void setSolo(beatrix::Project& project, int channel, bool on)
{
    beatrix::MixerTrack track = project.channel(channel).mixer();
    track.solo = on;
    project.channel(channel).setMixer(track);
}
} // namespace

TEST_CASE("all_channels_audible_by_default")
{
    const beatrix::Project project;

    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        CHECK(beatrix::isAudible(project, channel));
    }
}

TEST_CASE("muted_channel_is_not_audible")
{
    beatrix::Project project;
    setMute(project, 2, true);

    CHECK_FALSE(beatrix::isAudible(project, 2));
    CHECK(beatrix::isAudible(project, 1));
    CHECK(beatrix::isAudible(project, 3));
}

TEST_CASE("solo_makes_other_channels_inaudible")
{
    beatrix::Project project;
    setSolo(project, 3, true);

    CHECK(beatrix::isAudible(project, 3));
    CHECK_FALSE(beatrix::isAudible(project, 0));
    CHECK_FALSE(beatrix::isAudible(project, 7));
}

TEST_CASE("two_soloed_channels_are_both_audible")
{
    beatrix::Project project;
    setSolo(project, 1, true);
    setSolo(project, 5, true);

    CHECK(beatrix::isAudible(project, 1));
    CHECK(beatrix::isAudible(project, 5));
    CHECK_FALSE(beatrix::isAudible(project, 0));
    CHECK_FALSE(beatrix::isAudible(project, 4));
}

TEST_CASE("mute_wins_over_solo")
{
    beatrix::Project project;
    setSolo(project, 0, true);
    setMute(project, 0, true);
    setSolo(project, 1, true);

    CHECK_FALSE(beatrix::isAudible(project, 0));
    CHECK(beatrix::isAudible(project, 1));
    // The muted channel still counts as soloed, so the others stay silent.
    CHECK_FALSE(beatrix::isAudible(project, 2));
}

TEST_CASE("a_muted_soloed_channel_alone_still_silences_the_others")
{
    beatrix::Project project;
    setSolo(project, 0, true);
    setMute(project, 0, true);

    CHECK_FALSE(beatrix::isAudible(project, 0));
    CHECK_FALSE(beatrix::isAudible(project, 1));
}

TEST_CASE("invalid_channel_is_not_audible")
{
    const beatrix::Project project;

    CHECK_FALSE(beatrix::isAudible(project, -1));
    CHECK_FALSE(beatrix::isAudible(project, project.channelCount()));
}

TEST_CASE("master_mute_and_solo_are_ignored")
{
    beatrix::Project project;
    beatrix::MixerTrack master;
    master.mute = true;
    master.solo = true;
    project.setMaster(master);

    CHECK(beatrix::isAudible(project, 0));
}

TEST_CASE("any_channel_soloed_reports_a_solo_on_any_channel")
{
    beatrix::Project project;
    CHECK_FALSE(beatrix::anyChannelSoloed(project));

    setSolo(project, project.channelCount() - 1, true);

    CHECK(beatrix::anyChannelSoloed(project));
}

TEST_CASE("any_channel_soloed_ignores_the_master")
{
    beatrix::Project project;
    beatrix::MixerTrack master;
    master.solo = true;
    project.setMaster(master);

    CHECK_FALSE(beatrix::anyChannelSoloed(project));
}

TEST_CASE("track_is_audible_by_mute_solo_and_any_solo")
{
    beatrix::MixerTrack track;
    CHECK(beatrix::isAudible(track, false));
    CHECK_FALSE(beatrix::isAudible(track, true));

    track.solo = true;
    CHECK(beatrix::isAudible(track, true));

    track.mute = true;
    CHECK_FALSE(beatrix::isAudible(track, true));
    CHECK_FALSE(beatrix::isAudible(track, false));
}
