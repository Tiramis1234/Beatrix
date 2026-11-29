#include <beatrix/engine/Engine.h>
#include <beatrix/engine/PeakMeter.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <memory>

#include "support/FakeInstrument.h"

namespace
{
using beatrix::test::FakeInstrument;

constexpr int blockSize = 512;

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

void renderBlock(beatrix::Engine& engine)
{
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
}

// A playing engine whose channels 0 and 1 have fake instruments at the given levels.
struct PeakFixture
{
    PeakFixture(float level0, float level1)
    {
        engine.prepare(48000.0, blockSize);
        addFake(engine, 0, level0);
        addFake(engine, 1, level1);
        engine.play();
    }

    beatrix::Engine engine;
};
} // namespace

TEST_CASE("track_peak_is_measured_after_the_channel_volume")
{
    beatrix::Project project;
    project.channel(0).setMixer(trackWithVolume(-6.0F));
    PeakFixture fixture(0.5F, 0.25F);
    fixture.engine.setProject(project);

    renderBlock(fixture.engine);

    const float minusSixDb = juce::Decibels::decibelsToGain(-6.0F);
    CHECK(fixture.engine.trackPeak(0).left == Catch::Approx(0.5F * minusSixDb * centreGain).margin(1e-5));
    CHECK(fixture.engine.trackPeak(0).right == 0.0F); // read once already, so this is the next measurement
}

TEST_CASE("track_peaks_belong_to_their_own_channel")
{
    PeakFixture fixture(0.5F, 0.25F);

    renderBlock(fixture.engine);

    const auto first = fixture.engine.trackPeak(0);
    const auto second = fixture.engine.trackPeak(1);
    CHECK(first.left == Catch::Approx(0.5F * centreGain).margin(1e-5));
    CHECK(first.right == Catch::Approx(0.5F * centreGain).margin(1e-5));
    CHECK(second.left == Catch::Approx(0.25F * centreGain).margin(1e-5));
    CHECK(second.right == Catch::Approx(0.25F * centreGain).margin(1e-5));
}

TEST_CASE("track_peak_resets_after_reading")
{
    PeakFixture fixture(0.5F, 0.0F);
    renderBlock(fixture.engine);
    static_cast<void>(fixture.engine.trackPeak(0));

    const auto peak = fixture.engine.trackPeak(0);

    CHECK(peak.left == 0.0F);
    CHECK(peak.right == 0.0F);
}

TEST_CASE("track_peak_is_silent_without_an_instrument_or_while_stopped")
{
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    addFake(engine, 0, 0.5F);

    renderBlock(engine); // stopped: nothing is mixed
    const auto stopped = engine.trackPeak(0);
    engine.play();
    renderBlock(engine);

    CHECK(stopped.left == 0.0F);
    CHECK(engine.trackPeak(1).left == 0.0F); // channel 1 has no instrument
    CHECK(engine.trackPeak(0).left > 0.1F);  // channel 0 does
}

TEST_CASE("master_peak_is_measured_after_the_master_volume")
{
    beatrix::Project project;
    project.setMaster(trackWithVolume(-6.0F));
    PeakFixture fixture(0.25F, 0.5F);
    fixture.engine.setProject(project);

    renderBlock(fixture.engine);

    // Both channels are summed first, and the master volume is applied to the sum.
    const float expected = centreGain * 0.75F * juce::Decibels::decibelsToGain(-6.0F);
    const auto peak = fixture.engine.masterPeak();
    CHECK(peak.left == Catch::Approx(expected).margin(1e-5));
    CHECK(peak.right == Catch::Approx(expected).margin(1e-5));
    CHECK(fixture.engine.masterPeak().left == 0.0F);
}

TEST_CASE("master_clip_latches_above_zero_dbfs")
{
    beatrix::Project project;
    project.setMaster(trackWithVolume(6.0F)); // there is no limiter, so the sum goes above 1.0
    PeakFixture fixture(0.5F, 0.5F);
    fixture.engine.setProject(project);
    REQUIRE_FALSE(fixture.engine.masterClipped());

    renderBlock(fixture.engine);
    project.setMaster(trackWithVolume(-20.0F));
    fixture.engine.setProject(project);
    renderBlock(fixture.engine);
    renderBlock(fixture.engine);

    CHECK(fixture.engine.masterPeak().left > 1.0F);
    CHECK(fixture.engine.masterClipped()); // quiet blocks afterwards do not clear it

    fixture.engine.resetMasterClip();

    CHECK_FALSE(fixture.engine.masterClipped());
}

TEST_CASE("master_does_not_clip_below_zero_dbfs")
{
    PeakFixture fixture(0.25F, 0.25F);

    renderBlock(fixture.engine);

    CHECK_FALSE(fixture.engine.masterClipped());
}

TEST_CASE("previewed_channel_has_a_peak_while_stopped")
{
    beatrix::Engine engine;
    engine.prepare(48000.0, blockSize);
    addFake(engine, 2, 0.5F);

    engine.previewChannel(2);
    renderBlock(engine);

    CHECK(engine.trackPeak(2).left == Catch::Approx(0.5F * centreGain).margin(1e-5));
    CHECK(engine.masterPeak().left == Catch::Approx(0.5F * centreGain).margin(1e-5));
}

TEST_CASE("track_peak_of_an_invalid_channel_is_silent")
{
    PeakFixture fixture(0.5F, 0.25F);
    renderBlock(fixture.engine);

    CHECK(fixture.engine.trackPeak(-1).left == 0.0F);
    CHECK(fixture.engine.trackPeak(beatrix::Project::maxChannels).left == 0.0F);
    CHECK(fixture.engine.trackPeak(0).left > 0.1F); // a valid channel is not affected
}