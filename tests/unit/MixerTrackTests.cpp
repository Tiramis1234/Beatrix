#include <beatrix/model/Channel.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>

namespace
{
beatrix::MixerTrack trackWithVolume(float volumeDb)
{
    beatrix::MixerTrack track;
    track.volumeDb = volumeDb;
    return track;
}

beatrix::MixerTrack trackWithPan(float pan)
{
    beatrix::MixerTrack track;
    track.pan = pan;
    return track;
}
} // namespace

TEST_CASE("mixer_track_defaults_to_unity_centre_unmuted")
{
    const beatrix::MixerTrack track;

    CHECK(track.volumeDb == 0.0F);
    CHECK(track.pan == 0.0F);
    CHECK_FALSE(track.mute);
    CHECK_FALSE(track.solo);
}

TEST_CASE("volume_is_clamped_to_minus_60_and_plus_6_db")
{
    CHECK(beatrix::clamped(trackWithVolume(-60.5F)).volumeDb == -60.0F);
    CHECK(beatrix::clamped(trackWithVolume(-60.0F)).volumeDb == -60.0F);
    CHECK(beatrix::clamped(trackWithVolume(-12.0F)).volumeDb == -12.0F);
    CHECK(beatrix::clamped(trackWithVolume(6.0F)).volumeDb == 6.0F);
    CHECK(beatrix::clamped(trackWithVolume(6.5F)).volumeDb == 6.0F);
}

TEST_CASE("pan_is_clamped_to_minus_one_and_one")
{
    CHECK(beatrix::clamped(trackWithPan(-1.5F)).pan == -1.0F);
    CHECK(beatrix::clamped(trackWithPan(-1.0F)).pan == -1.0F);
    CHECK(beatrix::clamped(trackWithPan(0.25F)).pan == 0.25F);
    CHECK(beatrix::clamped(trackWithPan(1.0F)).pan == 1.0F);
    CHECK(beatrix::clamped(trackWithPan(1.5F)).pan == 1.0F);
}

TEST_CASE("clamping_keeps_mute_and_solo")
{
    beatrix::MixerTrack track;
    track.mute = true;
    track.solo = true;

    CHECK(beatrix::clamped(track) == track);
}

TEST_CASE("changed_fields_make_mixer_tracks_differ")
{
    const beatrix::MixerTrack original;
    CHECK(beatrix::MixerTrack() == original);

    CHECK_FALSE(trackWithVolume(-6.0F) == original);
    CHECK_FALSE(trackWithPan(0.5F) == original);

    beatrix::MixerTrack muted;
    muted.mute = true;
    CHECK_FALSE(muted == original);

    beatrix::MixerTrack soloed;
    soloed.solo = true;
    CHECK_FALSE(soloed == original);
}

TEST_CASE("channel_has_a_default_mixer_track")
{
    CHECK(beatrix::Channel().mixer() == beatrix::MixerTrack());
    CHECK(beatrix::Project().channel(7).mixer() == beatrix::MixerTrack());
}

TEST_CASE("channel_set_mixer_stores_clamped_track")
{
    beatrix::MixerTrack track;
    track.volumeDb = 100.0F;
    track.pan = -3.0F;
    track.mute = true;

    beatrix::Channel channel;
    channel.setMixer(track);

    CHECK(channel.mixer() == beatrix::clamped(track));
    CHECK(channel.mixer().volumeDb == 6.0F);
    CHECK(channel.mixer().pan == -1.0F);
    CHECK(channel.mixer().mute);
}

TEST_CASE("project_has_a_master_track")
{
    beatrix::Project project;
    CHECK(project.master() == beatrix::MixerTrack());

    project.setMaster(trackWithVolume(-100.0F));
    CHECK(project.master().volumeDb == -60.0F);

    project.setMaster(trackWithVolume(-12.0F));
    CHECK(project.master().volumeDb == -12.0F);
}
