#include <beatrix/engine/Engine.h>
#include <beatrix/model/Project.h>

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
using Note = FakeInstrument::Note;

constexpr int blockSize = 512;

// A channel at the centre gets cos(pi / 4) in both channels: the constant-power pan law.
const float centreGain = std::cos(juce::MathConstants<float>::pi / 4.0F);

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

void renderBlocks(beatrix::Engine& engine, int blocks)
{
    juce::AudioBuffer<float> buffer(2, blockSize);
    for (int block = 0; block < blocks; ++block)
    {
        engine.render(buffer, blockSize);
    }
}

// 120 BPM at 48 kHz: a step, and so a preview's gate, is 6000 samples long.
constexpr double sampleRate = 48000.0;
} // namespace

TEST_CASE("preview_triggers_the_channel_once")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 24); // 12288 samples

    // One note that lasts one step; the engine stays stopped.
    CHECK(fake.notes == std::vector<Note>{on(0), off(6000)});
    CHECK_FALSE(engine.isPlaying());
    CHECK(engine.playheadStep() == -1);
}

TEST_CASE("preview_gate_lasts_one_step_at_the_project_tempo")
{
    beatrix::Project project;
    project.setTempo(60.0);
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 30); // 15360 samples

    CHECK(fake.notes == std::vector<Note>{on(0), off(12000)});
}

TEST_CASE("preview_updates_the_instrument_before_the_note")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 1);

    using Call = FakeInstrument::Call;
    CHECK(fake.calls == std::vector<Call>{Call::update, Call::noteOn, Call::render});
}

TEST_CASE("preview_mixes_the_channel_into_the_output")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    addFake(engine, 0, 0.5F);

    engine.previewChannel(0);
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);

    CHECK(buffer.getSample(0, 0) == centreGain * 0.5F);
    CHECK(buffer.getSample(1, blockSize - 1) == centreGain * 0.5F);
}

TEST_CASE("preview_keeps_rendering_the_tail_after_the_gate")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 24);

    // The gate closes inside block 11, which is split there; a release or a one-shot sample keeps sounding.
    CHECK(fake.rendered == std::int64_t{24} * blockSize);
    CHECK(fake.segments.at(11) == FakeInstrument::Segment{.position = 5632, .start = 0, .length = 368});
    CHECK(fake.segments.at(12) == FakeInstrument::Segment{.position = 6000, .start = 368, .length = 144});
}

TEST_CASE("preview_while_stopped_leaves_the_other_channels_alone")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& previewed = addFake(engine, 0);
    FakeInstrument& other = addFake(engine, 1, 0.5F);

    engine.previewChannel(0);
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);

    CHECK_FALSE(previewed.calls.empty());
    CHECK(other.calls.empty());
    CHECK(buffer.getSample(0, 0) == 0.0F);
}

TEST_CASE("preview_again_restarts_the_note")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 2);
    engine.previewChannel(0);
    renderBlocks(engine, 14);

    CHECK(fake.notes == std::vector<Note>{on(0), off(1024), on(1024), off(7024)});
}

TEST_CASE("preview_after_the_gate_starts_a_new_note")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 12);
    engine.previewChannel(0);
    renderBlocks(engine, 1);

    CHECK(fake.notes == std::vector<Note>{on(0), off(6000), on(6144)});
}

TEST_CASE("stop_ends_the_preview")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);

    engine.previewChannel(0);
    renderBlocks(engine, 2);
    engine.stop();
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);
    engine.render(buffer, blockSize);

    CHECK(fake.notes == std::vector<Note>{on(0), off(1024)});
    CHECK(fake.rendered == 1024);
    CHECK(buffer.getSample(0, 0) == 0.0F);
}

TEST_CASE("preview_while_playing_starts_at_the_next_block_and_ends_at_the_next_step")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 1);
    engine.previewChannel(0);
    renderBlocks(engine, 12); // 6656 samples: step 1 starts at 6000

    CHECK(fake.notes == std::vector<Note>{on(512), off(6000)});
    CHECK(engine.isPlaying());
}

TEST_CASE("play_takes_over_from_a_preview")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(1, true);
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 1);
    engine.play();
    renderBlocks(engine, 13); // the pattern starts at sample 512, step 1 at 6512

    CHECK(fake.notes == std::vector<Note>{on(0), off(512), on(6512)});
}

TEST_CASE("preview_of_a_channel_without_an_instrument_does_nothing")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& other = addFake(engine, 1);

    engine.previewChannel(0);
    juce::AudioBuffer<float> buffer(2, blockSize);
    engine.render(buffer, blockSize);

    CHECK(other.calls.empty());
    CHECK(buffer.getSample(0, 0) == 0.0F);
}

TEST_CASE("preview_of_a_channel_beyond_the_project_does_nothing")
{
    beatrix::Project project;
    REQUIRE(project.removeChannel(7));
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 7);

    engine.previewChannel(7);
    renderBlocks(engine, 1);

    CHECK(fake.calls.empty());
}

TEST_CASE("preview_ignores_an_invalid_channel_index")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& first = addFake(engine, 0);
    FakeInstrument& last = addFake(engine, beatrix::Project::maxChannels - 1);

    engine.previewChannel(-1);
    engine.previewChannel(beatrix::Project::maxChannels);
    renderBlocks(engine, 1);

    CHECK(first.calls.empty());
    CHECK(last.calls.empty());
}

TEST_CASE("removing_an_instrument_during_a_preview_keeps_the_other_previews")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& kept = addFake(engine, 0);
    addFake(engine, 1);

    engine.previewChannel(0);
    engine.previewChannel(1);
    renderBlocks(engine, 1);
    engine.setInstrument(1, nullptr);
    renderBlocks(engine, 1);

    CHECK(kept.rendered == std::int64_t{2} * blockSize);
}

TEST_CASE("replacing_the_instrument_drops_the_preview_note")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& old = addFake(engine, 0);

    engine.previewChannel(0);
    renderBlocks(engine, 1);
    FakeInstrument& replacement = addFake(engine, 0);
    renderBlocks(engine, 24);

    // The new instrument is rendered without a note, so it gets no noteOff either.
    CHECK(old.notes == std::vector<Note>{on(0)});
    CHECK(replacement.notes.empty());
    CHECK(replacement.rendered == std::int64_t{24} * blockSize);
}

TEST_CASE("preview_gate_on_a_block_edge_renders_no_empty_segment")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, 6000);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    juce::AudioBuffer<float> buffer(2, 6000);
    engine.render(buffer, 6000);
    engine.render(buffer, 6000);

    using Segment = FakeInstrument::Segment;
    CHECK(fake.notes == std::vector<Note>{on(0), off(6000)});
    CHECK(fake.segments == std::vector<Segment>{{.position = 0, .start = 0, .length = 6000},
                                                {.position = 6000, .start = 0, .length = 6000}});
}

TEST_CASE("preview_of_channels_with_and_without_an_instrument_plays_the_one_with")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& fake = addFake(engine, 0);

    engine.previewChannel(0);
    engine.previewChannel(1);
    renderBlocks(engine, 1);

    CHECK(fake.notes == std::vector<Note>{on(0)});
}

TEST_CASE("preview_while_playing_of_a_channel_without_an_instrument_does_nothing")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& other = addFake(engine, 0);
    engine.play();

    engine.previewChannel(1);
    renderBlocks(engine, 2);

    CHECK(other.notes.empty());
    CHECK(engine.isPlaying());
}

TEST_CASE("preview_plays_only_the_requested_channel")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& first = addFake(engine, 0);
    FakeInstrument& previewed = addFake(engine, 3);
    FakeInstrument& last = addFake(engine, 7);

    engine.previewChannel(3);
    renderBlocks(engine, 1);

    CHECK(first.calls.empty());
    CHECK(last.calls.empty());
    CHECK(previewed.notes == std::vector<Note>{on(0)});
}

TEST_CASE("preview_while_playing_plays_only_the_requested_channel")
{
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    FakeInstrument& first = addFake(engine, 0);
    FakeInstrument& previewed = addFake(engine, 5);
    engine.play();
    renderBlocks(engine, 1);

    engine.previewChannel(5);
    renderBlocks(engine, 1);

    CHECK(first.notes.empty());
    CHECK(previewed.notes == std::vector<Note>{on(512)});
}
