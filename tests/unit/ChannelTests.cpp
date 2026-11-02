#include <beatrix/model/Channel.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("default_channel_is_named_channel_1")
{
    CHECK(beatrix::Channel().name() == "Channel 1");
}

TEST_CASE("channel_name_is_trimmed")
{
    beatrix::Channel channel;

    CHECK(channel.setName("  Kick \t"));
    CHECK(channel.name() == "Kick");
}

TEST_CASE("empty_channel_name_is_rejected")
{
    beatrix::Channel channel;
    REQUIRE(channel.setName("Kick"));

    CHECK_FALSE(channel.setName(""));
    CHECK(channel.name() == "Kick");

    CHECK_FALSE(channel.setName("  \t "));
    CHECK(channel.name() == "Kick");
}

TEST_CASE("channels_default_to_the_sampler")
{
    const beatrix::Channel channel;

    CHECK(channel.instrument() == beatrix::InstrumentType::sampler);
    CHECK(channel.sampler() == beatrix::SamplerParams());
    CHECK(channel.synth() == beatrix::SynthParams());
}

TEST_CASE("switching_instrument_keeps_both_parameter_sets")
{
    beatrix::SamplerParams sampler;
    sampler.samplePath = "samples/kick.wav";
    beatrix::SynthParams synth;
    synth.waveform = beatrix::Waveform::square;

    beatrix::Channel channel;
    channel.setSampler(sampler);
    channel.setSynth(synth);

    channel.setInstrument(beatrix::InstrumentType::synth);
    CHECK(channel.instrument() == beatrix::InstrumentType::synth);
    CHECK(channel.sampler() == sampler);
    CHECK(channel.synth() == synth);

    channel.setInstrument(beatrix::InstrumentType::sampler);
    CHECK(channel.instrument() == beatrix::InstrumentType::sampler);
    CHECK(channel.sampler() == sampler);
    CHECK(channel.synth() == synth);
}

TEST_CASE("channel_setters_store_clamped_parameters")
{
    beatrix::Channel channel;

    beatrix::SamplerParams sampler;
    sampler.gainDb = 100.0F;
    channel.setSampler(sampler);
    CHECK(channel.sampler().gainDb == beatrix::maxGainDb);

    beatrix::SynthParams synth;
    synth.note = 200;
    channel.setSynth(synth);
    CHECK(channel.synth().note == 127);
}

TEST_CASE("changed_fields_make_channels_differ")
{
    const beatrix::Channel original;

    beatrix::Channel renamed;
    REQUIRE(renamed.setName("Kick"));
    CHECK_FALSE(renamed == original);

    beatrix::Channel otherInstrument;
    otherInstrument.setInstrument(beatrix::InstrumentType::synth);
    CHECK_FALSE(otherInstrument == original);

    beatrix::SamplerParams sampler;
    sampler.gainDb = -6.0F;
    beatrix::Channel otherSampler;
    otherSampler.setSampler(sampler);
    CHECK_FALSE(otherSampler == original);

    beatrix::SynthParams synth;
    synth.note = 60;
    beatrix::Channel otherSynth;
    otherSynth.setSynth(synth);
    CHECK_FALSE(otherSynth == original);

    beatrix::MixerTrack track;
    track.mute = true;
    beatrix::Channel otherMixer;
    otherMixer.setMixer(track);
    CHECK_FALSE(otherMixer == original);
}
