#include <beatrix/engine/Engine.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "support/FakeInstrument.h"

namespace
{
using beatrix::test::FakeInstrument;

constexpr int blockSize = 512;

// The gain of -6 dB, which is a little more than one half.
const float minusSixDbGain = juce::Decibels::decibelsToGain(-6.0F);

// A channel at the centre gets cos(pi / 4) in both channels: the constant-power pan law, about -3 dB.
const float centreGain = std::cos(juce::MathConstants<float>::pi / 4.0F);

void addFake(beatrix::Engine& engine, int channel, float level)
{
    engine.setInstrument(channel, std::make_unique<FakeInstrument>(level));
}

beatrix::MixerTrack trackWithVolume(float volumeDb)
{
    beatrix::MixerTrack track;
    track.volumeDb = volumeDb;
    return track;
}

// True when both channels are within a tiny margin of value in [start, end).
bool isNear(const juce::AudioBuffer<float>& buffer, int start, int end, float value)
{
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = start; i < end; ++i)
        {
            if (buffer.getSample(channel, i) != Catch::Approx(value).margin(1e-6))
            {
                return false;
            }
        }
    }
    return true;
}

// True when the first channel never falls by 0.0015 or more from one sample to the next (the ramp is 1 / 960 per
// sample), so there is no click.
bool fallsInSmallSteps(const juce::AudioBuffer<float>& buffer)
{
    for (int i = 1; i < buffer.getNumSamples(); ++i)
    {
        if (buffer.getSample(0, i - 1) - buffer.getSample(0, i) >= 0.0015F)
        {
            return false;
        }
    }
    return true;
}
} // namespace

TEST_CASE("master_volume_scales_the_mix")
{
    beatrix::Project project;
    project.setMaster(trackWithVolume(-6.0F));
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 0.25F);
    addFake(engine, 1, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);

    // Both channels are summed first, and the master gain is applied to the sum.
    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.75F * minusSixDbGain));
}

TEST_CASE("channel_volume_scales_only_its_channel")
{
    beatrix::Project project;
    project.channel(0).setMixer(trackWithVolume(-6.0F));
    project.channel(2).setMixer(trackWithVolume(beatrix::minGainDb));
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 0.25F);
    addFake(engine, 1, 0.5F);
    addFake(engine, 2, 0.125F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);

    // Channel 0 is attenuated, channel 1 is untouched and channel 2 is silent.
    CHECK(isNear(buffer, 0, blockSize, centreGain * ((0.25F * minusSixDbGain) + 0.5F)));
}

TEST_CASE("channel_and_master_volume_are_both_applied")
{
    beatrix::Project project;
    project.channel(0).setMixer(trackWithVolume(-6.0F));
    project.setMaster(trackWithVolume(-6.0F));
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);

    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.5F * minusSixDbGain * minusSixDbGain));
}

TEST_CASE("channel_buffers_do_not_carry_over_between_blocks")
{
    beatrix::Project project;
    project.channel(0).setMixer(trackWithVolume(-6.0F));
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);
    engine.render(buffer, blockSize);

    // Instruments add to their buffer, so a second block must start from silence and not from the first block.
    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.5F * minusSixDbGain));
}

TEST_CASE("a_split_block_applies_the_volume_to_every_segment")
{
    // 120 BPM at 48 kHz: the second step starts at sample 6000, in the middle of this block.
    beatrix::Project project;
    project.channel(0).setMixer(trackWithVolume(-6.0F));
    beatrix::Engine engine;
    engine.prepare(48000.0, 8192);
    engine.setProject(project);
    addFake(engine, 0, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, 8192);

    engine.render(buffer, 8192);

    CHECK(isNear(buffer, 0, 8192, centreGain * 0.5F * minusSixDbGain));
}

TEST_CASE("volume_applies_to_the_rendered_samples_only")
{
    beatrix::Project project;
    project.setMaster(trackWithVolume(-6.0F));
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::FloatVectorOperations::fill(buffer.getWritePointer(0), 1.0F, blockSize);
    juce::FloatVectorOperations::fill(buffer.getWritePointer(1), 1.0F, blockSize);

    engine.render(buffer, 256);

    CHECK(isNear(buffer, 0, 256, centreGain * 0.5F * minusSixDbGain));
    CHECK(isNear(buffer, 256, blockSize, 1.0F));
}

TEST_CASE("volume_changes_are_smoothed_in_the_engine")
{
    beatrix::Project project;
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 1.0F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
    REQUIRE(isNear(buffer, 0, blockSize, centreGain));

    SECTION("master")
    {
        project.setMaster(trackWithVolume(beatrix::minGainDb));
    }

    SECTION("channel")
    {
        project.channel(0).setMixer(trackWithVolume(beatrix::minGainDb));
    }

    engine.setProject(project);
    engine.render(buffer, blockSize);

    // 20 ms are 960 samples: the block starts near the old volume and ends about halfway down.
    CHECK(buffer.getSample(0, 0) > 0.99F * centreGain);
    CHECK(buffer.getSample(0, blockSize - 1) == Catch::Approx(centreGain * (1.0F - (512.0F / 960.0F))).margin(0.02));
    CHECK(fallsInSmallSteps(buffer));
}

TEST_CASE("a_project_with_a_quiet_channel_starts_at_that_volume")
{
    beatrix::Project project;
    project.channel(0).setMixer(trackWithVolume(-6.0F));
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 1.0F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);

    CHECK(buffer.getSample(0, 0) == Catch::Approx(centreGain * minusSixDbGain).margin(1e-6));
}

TEST_CASE("an_engine_without_prepare_mixes_blocks_of_512_samples")
{
    beatrix::Project project;
    project.setMaster(trackWithVolume(-6.0F));
    beatrix::Engine engine;
    engine.setProject(project);
    addFake(engine, 0, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);

    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.5F * minusSixDbGain));
}

TEST_CASE("a_channel_without_an_instrument_is_not_processed")
{
    beatrix::Project project;
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 1.0F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
    engine.setInstrument(0, nullptr);
    project.channel(0).setMixer(trackWithVolume(beatrix::minGainDb));
    engine.setProject(project);
    engine.render(buffer, blockSize);
    REQUIRE(isNear(buffer, 0, blockSize, 0.0F));

    addFake(engine, 0, 1.0F);
    engine.render(buffer, blockSize);

    // Nothing ran the volume of the empty channel, so it keeps its last gain and ramps down from 1 now.
    CHECK(buffer.getSample(0, 0) > 0.99F * centreGain);
    CHECK(buffer.getSample(0, blockSize - 1) == Catch::Approx(centreGain * (1.0F - (512.0F / 960.0F))).margin(0.02));
}

TEST_CASE("inaudible_channel_renders_silence")
{
    beatrix::Project project;
    beatrix::MixerTrack track;

    SECTION("muted")
    {
        track.mute = true;
        project.channel(0).setMixer(track);
    }

    SECTION("not soloed while another channel is")
    {
        track.solo = true;
        project.channel(1).setMixer(track);
    }

    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 0.25F);
    addFake(engine, 1, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);

    // Silent from the first block: only channel 1 is heard.
    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.5F));
}

TEST_CASE("muting_during_playback_is_smoothed")
{
    beatrix::Project project;
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 1.0F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
    REQUIRE(isNear(buffer, 0, blockSize, centreGain));

    beatrix::MixerTrack track;
    track.mute = true;
    project.channel(0).setMixer(track);
    engine.setProject(project);
    engine.render(buffer, blockSize);

    // Muting ramps down like a volume change to silence, so there is no click.
    CHECK(buffer.getSample(0, 0) > 0.99F * centreGain);
    CHECK(buffer.getSample(0, blockSize - 1) == Catch::Approx(centreGain * (1.0F - (512.0F / 960.0F))).margin(0.02));
    CHECK(fallsInSmallSteps(buffer));
}

TEST_CASE("muted_instrument_keeps_rendering")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    beatrix::MixerTrack track;
    track.mute = true;
    project.channel(0).setMixer(track);
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    auto fake = std::make_unique<FakeInstrument>(1.0F);
    const FakeInstrument& recorder = *fake;
    engine.setInstrument(0, std::move(fake));
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.render(buffer, blockSize);

    // The instrument still plays its note, so unmuting in the middle of a sample is seamless.
    CHECK(recorder.noteOnSamples() == std::vector<std::int64_t>{0});
    CHECK(recorder.rendered == blockSize);
    CHECK(isNear(buffer, 0, blockSize, 0.0F));
}

TEST_CASE("muting_while_stopped_is_silent_at_next_play")
{
    beatrix::Project project;
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 1.0F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
    REQUIRE(isNear(buffer, 0, blockSize, centreGain));
    engine.stop();
    engine.render(buffer, blockSize);

    beatrix::MixerTrack track;
    track.mute = true;
    project.channel(0).setMixer(track);
    engine.setProject(project);
    engine.play();
    engine.render(buffer, blockSize);

    // The stop forgot the old gain, so the first block of the new playback is silent at once.
    CHECK(isNear(buffer, 0, blockSize, 0.0F));
}

TEST_CASE("unmuting_during_playback_is_smoothed")
{
    beatrix::Project project;
    beatrix::MixerTrack track;
    track.mute = true;
    project.channel(0).setMixer(track);
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 1.0F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
    REQUIRE(isNear(buffer, 0, blockSize, 0.0F));

    track.mute = false;
    project.channel(0).setMixer(track);
    engine.setProject(project);
    engine.render(buffer, blockSize);

    // Unmuting ramps up like a volume change from silence, so there is no click.
    CHECK(buffer.getSample(0, 0) < 0.01F);
    CHECK(buffer.getSample(0, blockSize - 1) == Catch::Approx(centreGain * 512.0F / 960.0F).margin(0.02));
    for (int i = 1; i < blockSize; ++i)
    {
        CHECK(buffer.getSample(0, i) - buffer.getSample(0, i - 1) < 0.0015F);
    }
}

TEST_CASE("master_volume_changed_while_stopped_applies_at_next_play")
{
    beatrix::Project project;
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    engine.setProject(project);
    addFake(engine, 0, 1.0F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
    engine.stop();
    engine.render(buffer, blockSize);

    project.setMaster(trackWithVolume(beatrix::minGainDb));
    engine.setProject(project);
    engine.play();
    engine.render(buffer, blockSize);

    CHECK(isNear(buffer, 0, blockSize, 0.0F));
}
