#include <beatrix/engine/Engine.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "support/FakeInstrument.h"

namespace
{
using beatrix::test::FakeInstrument;
using Note = FakeInstrument::Note;
using Call = FakeInstrument::Call;

constexpr int blockSize = 512;

// A channel at the centre gets cos(pi / 4) in both channels: the constant-power pan law, about -3 dB.
const float centreGain = std::cos(juce::MathConstants<float>::pi / 4.0F);

// The gain of -6 dB, which is a little more than one half.
const float minusSixDbGain = juce::Decibels::decibelsToGain(-6.0F);

FakeInstrument& addFake(beatrix::Engine& engine, int channel, float level = 0.0F)
{
    auto fake = std::make_unique<FakeInstrument>(level);
    FakeInstrument& reference = *fake;
    engine.setInstrument(channel, std::move(fake));
    return reference;
}

Note on(std::int64_t sample)
{
    return {.on = true, .sample = sample};
}

Note off(std::int64_t sample)
{
    return {.on = false, .sample = sample};
}

// A stopped engine at 48 kHz and 120 BPM, where one step is 6000 samples.
beatrix::Engine& prepared(beatrix::Engine& engine)
{
    engine.prepare(48000.0, blockSize);
    return engine;
}

void renderBlocks(beatrix::Engine& engine, int blocks)
{
    juce::AudioBuffer<float> buffer(2, blockSize);
    for (int block = 0; block < blocks; ++block)
    {
        engine.render(buffer, blockSize);
    }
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
} // namespace

TEST_CASE("preview_triggers_the_channel_once")
{
    beatrix::Engine engine;
    prepared(engine);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.previewChannel(0);
    engine.render(buffer, blockSize);

    // The channel is heard at once, although the transport stays stopped.
    CHECK(fake.notes == std::vector<Note>{on(0)});
    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.5F));
    CHECK_FALSE(engine.isPlaying());
    CHECK(engine.playheadStep() == -1);
    // The instrument gets its channel before the note, as in playback.
    REQUIRE(fake.calls.size() >= 3);
    CHECK(std::vector<Call>(fake.calls.begin(), fake.calls.begin() + 3) ==
          std::vector<Call>{Call::update, Call::noteOn, Call::render});

    renderBlocks(engine, 4);
    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{0}); // one request, one note
}

TEST_CASE("preview_gate_lasts_one_step_while_stopped")
{
    beatrix::Engine engine;
    prepared(engine);
    beatrix::Project project;

    SECTION("at_the_default_tempo")
    {
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 0, 0.5F);
        engine.previewChannel(0);

        renderBlocks(engine, 14); // 7168 samples

        CHECK(fake.notes == std::vector<Note>{on(0), off(6000)});
        // The step ends inside a block, which is split on the exact sample.
        CHECK(fake.segments.at(11) == FakeInstrument::Segment{.position = 5632, .start = 0, .length = 368});
        CHECK(fake.segments.at(12) == FakeInstrument::Segment{.position = 6000, .start = 368, .length = 144});
        // The instrument keeps rendering after noteOff, so a one-shot sample plays to its end.
        CHECK(fake.rendered == 7168);
    }

    SECTION("at_a_slower_tempo")
    {
        project.setTempo(60.0);
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 0, 0.5F);
        engine.previewChannel(0);

        renderBlocks(engine, 25); // 12800 samples

        CHECK(fake.notes == std::vector<Note>{on(0), off(12000)});
    }

    SECTION("when_the_step_ends_on_a_block_edge")
    {
        engine.prepare(48000.0, 6000);
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 0, 0.5F);
        engine.previewChannel(0);
        juce::AudioBuffer<float> buffer(2, 6000);

        engine.render(buffer, 6000);
        engine.render(buffer, 6000);

        CHECK(fake.notes == std::vector<Note>{on(0), off(6000)});
        CHECK(fake.segments == std::vector<FakeInstrument::Segment>{{0, 0, 6000}, {6000, 0, 6000}});
    }
}

TEST_CASE("preview_again_restarts_the_note")
{
    beatrix::Engine engine;
    prepared(engine);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);
    engine.previewChannel(0);
    renderBlocks(engine, 1);

    engine.previewChannel(0);
    renderBlocks(engine, 13); // up to 7168 samples

    // The open gate is closed first, and the new one lasts a full step again.
    CHECK(fake.notes == std::vector<Note>{on(0), off(512), on(512), off(6512)});
}

TEST_CASE("stopped_preview_renders_only_the_previewed_channel")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    beatrix::Engine engine;
    prepared(engine);
    engine.setProject(project);
    FakeInstrument& other = addFake(engine, 0, 0.5F);
    FakeInstrument& previewed = addFake(engine, 1, 0.25F);
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.previewChannel(1);
    engine.render(buffer, blockSize);

    CHECK(other.calls.empty());
    CHECK(previewed.notes == std::vector<Note>{on(0)});
    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.25F));
}

TEST_CASE("stop_ends_the_preview")
{
    beatrix::Engine engine;
    prepared(engine);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);
    engine.previewChannel(0);
    renderBlocks(engine, 1);
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.stop();
    engine.render(buffer, blockSize);

    // The open gate is closed and the channel is silent from then on.
    CHECK(fake.notes == std::vector<Note>{on(0), off(512)});
    CHECK(isNear(buffer, 0, blockSize, 0.0F));
    const std::size_t callsAfterStop = fake.calls.size();
    engine.render(buffer, blockSize);
    CHECK(fake.calls.size() == callsAfterStop);
}

TEST_CASE("preview_right_after_stop_still_plays")
{
    beatrix::Engine engine;
    prepared(engine);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.stop();
    engine.previewChannel(0); // no block in between: the stop is handled first
    engine.render(buffer, blockSize);

    CHECK(fake.notes == std::vector<Note>{on(0)});
    CHECK(isNear(buffer, 0, blockSize, centreGain * 0.5F));
}

TEST_CASE("preview_while_playing_closes_at_the_next_step")
{
    beatrix::Project project;
    beatrix::Engine engine;
    prepared(engine);

    SECTION("a_channel_without_an_open_gate")
    {
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 0);
        engine.play();
        renderBlocks(engine, 14); // 7168 samples; step 1 started at 6000

        engine.previewChannel(0);
        renderBlocks(engine, 10); // up to 12288; step 2 starts at 12000

        CHECK(fake.notes == std::vector<Note>{on(7168), off(12000)});
        CHECK(engine.isPlaying());
    }

    SECTION("a_channel_whose_step_is_sounding")
    {
        project.channel(0).pattern().setStep(1, true);
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 0);
        engine.play();
        renderBlocks(engine, 14);

        engine.previewChannel(0);
        renderBlocks(engine, 10);

        CHECK(fake.notes == std::vector<Note>{on(6000), off(7168), on(7168), off(12000)});
    }
}

TEST_CASE("play_closes_an_open_preview_gate")
{
    beatrix::Engine engine;
    prepared(engine);
    FakeInstrument& fake = addFake(engine, 0);
    engine.previewChannel(0);
    renderBlocks(engine, 1);

    engine.play();
    renderBlocks(engine, 1);

    // Step 1 starts at sample 512 and its gate closes the preview's; the step is off, so no note follows.
    CHECK(fake.notes == std::vector<Note>{on(0), off(512)});
}

TEST_CASE("preview_goes_through_the_channel_mixer")
{
    beatrix::Project project;
    beatrix::MixerTrack track;
    float expected = 0.0F;

    SECTION("channel_volume")
    {
        track.volumeDb = -6.0F;
        expected = centreGain * 0.5F * minusSixDbGain;
    }

    SECTION("muted_channel")
    {
        track.mute = true;
    }

    project.channel(0).setMixer(track);
    beatrix::Engine engine;
    prepared(engine);
    engine.setProject(project);
    addFake(engine, 0, 0.5F);
    juce::AudioBuffer<float> buffer(2, blockSize);

    engine.previewChannel(0);
    engine.render(buffer, blockSize);

    CHECK(isNear(buffer, 0, blockSize, expected));
}

TEST_CASE("invalid_or_missing_channel_preview_is_ignored")
{
    beatrix::Project project;
    beatrix::Engine engine;
    prepared(engine);
    juce::AudioBuffer<float> buffer(2, blockSize);

    SECTION("an_index_outside_the_engine")
    {
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 0, 0.5F);

        engine.previewChannel(-1);
        engine.previewChannel(beatrix::Project::maxChannels);
        engine.render(buffer, blockSize);

        CHECK(fake.calls.empty());
        CHECK(isNear(buffer, 0, blockSize, 0.0F));
    }

    SECTION("a_channel_without_an_instrument")
    {
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 1, 0.5F);

        engine.previewChannel(0);
        engine.render(buffer, blockSize);

        CHECK(fake.calls.empty());
        CHECK(isNear(buffer, 0, blockSize, 0.0F));
    }

    SECTION("a_channel_the_project_does_not_have")
    {
        REQUIRE(project.removeChannel(7));
        engine.setProject(project);
        FakeInstrument& fake = addFake(engine, 7, 0.5F);

        engine.previewChannel(7);
        engine.render(buffer, blockSize);

        CHECK(fake.calls.empty());
        CHECK(isNear(buffer, 0, blockSize, 0.0F));
    }
}
