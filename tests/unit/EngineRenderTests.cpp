#include <beatrix/engine/Engine.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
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

// A channel at the centre gets cos(pi / 4) in both channels: the constant-power pan law, about -3 dB.
const float centreGain = std::cos(juce::MathConstants<float>::pi / 4.0F);

// Gives the engine a fake instrument for the channel and returns it so the test can look at what it recorded.
FakeInstrument& addFake(beatrix::Engine& engine, int channel, float level = 0.0F)
{
    auto fake = std::make_unique<FakeInstrument>(level);
    FakeInstrument& reference = *fake;
    engine.setInstrument(channel, std::move(fake));
    return reference;
}

using Note = FakeInstrument::Note;

Note on(std::int64_t sample)
{
    return {.on = true, .sample = sample};
}

Note off(std::int64_t sample)
{
    return {.on = false, .sample = sample};
}

// Renders the given number of 512-sample blocks.
void renderBlocks(beatrix::Engine& engine, int blocks)
{
    constexpr int blockSize = 512;
    juce::AudioBuffer<float> buffer(2, blockSize);
    for (int block = 0; block < blocks; ++block)
    {
        engine.render(buffer, blockSize);
    }
}

void fill(juce::AudioBuffer<float>& buffer, float value)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        juce::FloatVectorOperations::fill(buffer.getWritePointer(channel), value, buffer.getNumSamples());
    }
}

// True when both channels hold exactly value in [start, end).
bool hasLevel(const juce::AudioBuffer<float>& buffer, int start, int end, float value)
{
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = start; i < end; ++i)
        {
            if (buffer.getSample(channel, i) != value)
            {
                return false;
            }
        }
    }
    return true;
}
} // namespace

TEST_CASE("stopped_engine_renders_silence")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);

    juce::AudioBuffer<float> buffer(2, 512);
    fill(buffer, 0.25F);

    engine.render(buffer, 512);

    CHECK(hasLevel(buffer, 0, 512, 0.0F));
    CHECK(fake.calls.empty());
    CHECK_FALSE(engine.isPlaying());
    CHECK(engine.playheadStep() == -1);
}

TEST_CASE("play_and_stop_change_is_playing")
{
    beatrix::Engine engine;
    CHECK_FALSE(engine.isPlaying());

    engine.stop();
    CHECK_FALSE(engine.isPlaying());

    engine.play();
    CHECK(engine.isPlaying());

    engine.play();
    CHECK(engine.isPlaying());

    engine.stop();
    CHECK_FALSE(engine.isPlaying());
}

TEST_CASE("step_boundary_inside_a_block_splits_rendering")
{
    // 120 BPM at 48 kHz: a step is 6000 samples, so steps start at 0, 6000, 12000, ...
    using Segment = FakeInstrument::Segment;
    beatrix::Engine engine;

    SECTION("a_boundary_inside_the_block")
    {
        engine.prepare(48000.0, 8192);
        FakeInstrument& fake = addFake(engine, 0, 0.5F);
        engine.play();
        juce::AudioBuffer<float> buffer(2, 8192);

        engine.render(buffer, 8192);

        // No empty segment for the step that starts at sample 0.
        CHECK(fake.segments == std::vector<Segment>{{0, 0, 6000}, {6000, 6000, 2192}});
        CHECK(hasLevel(buffer, 0, 8192, centreGain * 0.5F));
    }

    SECTION("a_boundary_on_the_block_edge")
    {
        engine.prepare(48000.0, 6000);
        FakeInstrument& fake = addFake(engine, 0, 0.5F);
        engine.play();
        juce::AudioBuffer<float> buffer(2, 6000);

        engine.render(buffer, 6000);
        engine.render(buffer, 6000);

        CHECK(fake.segments == std::vector<Segment>{{0, 0, 6000}, {6000, 0, 6000}});
    }
}

TEST_CASE("instrument_output_is_added_to_a_cleared_buffer")
{
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    addFake(engine, 0, 0.25F);
    addFake(engine, 1, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, 512);
    fill(buffer, 1.0F);

    engine.render(buffer, 256);

    // The old content is gone and both instruments are summed; beyond numSamples nothing is touched.
    CHECK(hasLevel(buffer, 0, 256, centreGain * 0.75F));
    CHECK(hasLevel(buffer, 256, 512, 1.0F));
}

TEST_CASE("active_step_triggers_note_on_at_the_step_sample")
{
    // 120 BPM at 48 kHz: step 0 starts at sample 0 and step 2 at sample 12000.
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    project.channel(0).pattern().setStep(2, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 24); // 12288 samples

    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{0, 12000});
}

TEST_CASE("inactive_step_does_not_trigger")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(1, true);
    project.channel(1).pattern().setStep(2, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& first = addFake(engine, 0);
    FakeInstrument& second = addFake(engine, 1);
    engine.play();

    renderBlocks(engine, 36); // 18432 samples: steps 0 to 3 have started

    CHECK(first.noteOnSamples() == std::vector<std::int64_t>{6000});
    CHECK(second.noteOnSamples() == std::vector<std::int64_t>{12000});
}

TEST_CASE("tempo_and_sample_rate_come_from_the_project_and_prepare")
{
    // 100 BPM at 48 kHz: a step is 7200 samples (the defaults would give 6000 or 6615).
    beatrix::Project project;
    project.setTempo(100.0);
    project.channel(0).pattern().setStep(1, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 15); // 7680 samples

    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{7200});
}

TEST_CASE("note_off_follows_one_step_after_note_on")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(1, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 36); // 18432 samples

    // The gate closes at the next step boundary even though step 2 is off.
    CHECK(fake.notes == std::vector<Note>{on(6000), off(12000)});
}

TEST_CASE("consecutive_active_steps_send_note_off_before_note_on")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(1, true);
    project.channel(0).pattern().setStep(2, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 30); // 15360 samples

    CHECK(fake.notes == std::vector<Note>{on(6000), off(12000), on(12000)});
}

TEST_CASE("play_after_stop_starts_at_step_one")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();
    renderBlocks(engine, 14); // 7168 samples, a bit more than one step
    REQUIRE(fake.notes == std::vector<Note>{on(0), off(6000)});
    engine.stop();

    SECTION("play_right_after_stop")
    {
        engine.play();
    }

    SECTION("play_after_a_stopped_block")
    {
        renderBlocks(engine, 1);
        engine.play();
    }

    // Either way playback starts again with step 1 at the first sample.
    fake.clearRecording();
    renderBlocks(engine, 12); // 6144 samples
    CHECK(fake.notes == std::vector<Note>{on(0), off(6000)});
}

TEST_CASE("play_while_playing_does_not_restart")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(2, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();
    renderBlocks(engine, 14); // 7168 samples

    // Already playing, so nothing changes: step 2 still starts at sample 12000 of the run (12288 samples in all).
    // A restart would have moved it to 7168 + 12000.
    engine.play();
    renderBlocks(engine, 10);

    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{12000});
}

TEST_CASE("stop_sends_note_off_to_open_gates")
{
    using Call = FakeInstrument::Call;
    beatrix::Project project;
    project.channel(0).pattern().setStep(1, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);
    engine.play();
    renderBlocks(engine, 14); // 7168 samples: step 1 started at 6000 and its gate is still open
    REQUIRE(fake.notes == std::vector<Note>{on(6000)});

    SECTION("a_stopped_block_closes_the_gate_and_stays_silent")
    {
        const std::size_t callsBefore = fake.calls.size();
        engine.stop();
        juce::AudioBuffer<float> buffer(2, 512);
        fill(buffer, 0.25F);

        engine.render(buffer, 512);

        CHECK(fake.notes == std::vector<Note>{on(6000), off(7168)});
        CHECK(fake.calls.size() == callsBefore + 2); // only the noteOff and the reset: no update and no render
        CHECK(hasLevel(buffer, 0, 512, 0.0F));

        engine.render(buffer, 512); // the gate is closed now, so a second stopped block does nothing
        CHECK(fake.calls.size() == callsBefore + 2);
    }

    SECTION("a_restart_closes_the_gate_before_anything_else")
    {
        fake.clearRecording();
        engine.stop();
        engine.play(); // no block in between

        renderBlocks(engine, 1);

        REQUIRE_FALSE(fake.calls.empty());
        CHECK(fake.calls.front() == Call::noteOff);
    }
}

TEST_CASE("stop_sends_note_off_to_every_open_gate")
{
    beatrix::Project project;
    for (const int channel : {0, 2, 7})
    {
        project.channel(channel).pattern().setStep(1, true);
    }
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& first = addFake(engine, 0);
    FakeInstrument& idle = addFake(engine, 1); // its pattern is empty, so its gate never opens
    FakeInstrument& third = addFake(engine, 2);
    FakeInstrument& last = addFake(engine, 7);
    engine.play();
    renderBlocks(engine, 14); // 7168 samples: step 1 started at 6000 and three gates are open

    engine.stop();
    renderBlocks(engine, 1); // the stopped block closes every open gate

    CHECK(first.notes == std::vector<Note>{on(6000), off(7168)});
    CHECK(third.notes == std::vector<Note>{on(6000), off(7168)});
    CHECK(last.notes == std::vector<Note>{on(6000), off(7168)});
    CHECK(idle.notes.empty());
}

TEST_CASE("stop_resets_every_instrument_after_releasing_gates")
{
    using Call = FakeInstrument::Call;
    beatrix::Project project;
    REQUIRE(project.removeChannel(7)); // 7 channels are left
    project.channel(0).pattern().setStep(1, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& open = addFake(engine, 0);
    FakeInstrument& idle = addFake(engine, 1);   // its pattern is empty, so its gate never opens
    FakeInstrument& beyond = addFake(engine, 7); // not played, but it is silenced too
    engine.play();
    renderBlocks(engine, 14); // 7168 samples: step 1 started at 6000 and the gate of channel 0 is open
    open.clearRecording();
    idle.clearRecording();

    engine.stop();
    renderBlocks(engine, 2); // only the first stopped block handles the stop

    CHECK(open.calls == std::vector<Call>{Call::noteOff, Call::reset});
    CHECK(idle.calls == std::vector<Call>{Call::reset});
    CHECK(beyond.calls == std::vector<Call>{Call::reset});
}

TEST_CASE("render_without_stop_does_not_reset")
{
    using Call = FakeInstrument::Call;
    beatrix::Project project;
    project.channel(0).pattern().setStep(1, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 30); // two steps and the gate closing between them

    CHECK(std::ranges::find(fake.calls, Call::reset) == fake.calls.end());
}

TEST_CASE("a_released_gate_is_not_released_twice")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(1, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();
    renderBlocks(engine, 14); // 7168 samples: step 1 started at 6000 and its gate is open
    engine.stop();
    renderBlocks(engine, 1);
    REQUIRE(fake.noteOffSamples() == std::vector<std::int64_t>{7168});

    // Every restart after this one finds the gate closed: stopping again, and playing and stopping without a note.
    engine.stop();
    renderBlocks(engine, 1);
    engine.play();
    renderBlocks(engine, 1);
    engine.stop();
    renderBlocks(engine, 1);

    CHECK(fake.noteOffSamples() == std::vector<std::int64_t>{7168});
}

TEST_CASE("playhead_reports_the_sounding_step")
{
    // 120 BPM at 48 kHz: a step is 6000 samples, so a block of 512 can end anywhere inside a step.
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.play();
    CHECK(engine.playheadStep() == 0); // before the first block

    // {blocks rendered so far, sounding step}: the blocks end at 5632, 6144, 11776, 12288, 95744 and 96256 samples.
    const std::vector<std::pair<int, int>> expectations{{11, 0}, {12, 1}, {23, 1}, {24, 2}, {187, 15}, {188, 0}};
    int blocks = 0;
    for (const auto& [target, step] : expectations)
    {
        renderBlocks(engine, target - blocks);
        blocks = target;
        CHECK(engine.playheadStep() == step);
    }

    // The same rule at the end of every one of the first 200 blocks.
    beatrix::Engine other;
    other.prepare(48000.0, 512);
    other.play();
    for (int block = 1; block <= 200; ++block)
    {
        renderBlocks(other, 1);
        const int lastSample = (block * 512) - 1;
        CHECK(other.playheadStep() == (lastSample / 6000) % 16);
    }
}

TEST_CASE("playhead_is_minus_one_when_stopped_and_zero_after_play")
{
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    CHECK(engine.playheadStep() == -1);

    engine.play();
    CHECK(engine.playheadStep() == 0);

    renderBlocks(engine, 12); // 6144 samples: step 1 has started
    CHECK(engine.playheadStep() == 1);

    engine.play(); // already playing, so the playhead stays
    CHECK(engine.playheadStep() == 1);

    engine.stop();
    CHECK(engine.playheadStep() == -1);

    engine.play();
    CHECK(engine.playheadStep() == 0); // right away, before the next block
    renderBlocks(engine, 1);
    CHECK(engine.playheadStep() == 0);
}

TEST_CASE("update_runs_once_per_block_before_any_note")
{
    using enum FakeInstrument::Call;
    beatrix::Project project;
    REQUIRE(project.channel(0).setName("Kick"));
    project.channel(0).pattern().setStep(0, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& first = addFake(engine, 0);
    FakeInstrument& second = addFake(engine, 1);
    engine.play();

    renderBlocks(engine, 3);

    // Every instrument gets its own channel of the current project at the start of each block.
    CHECK(first.updates == std::vector<beatrix::Channel>(3, project.channel(0)));
    CHECK(second.updates == std::vector<beatrix::Channel>(3, project.channel(1)));

    // The first block: update, then the note of step 1 at sample 0 and the rendering; later blocks: update, render.
    const std::vector<FakeInstrument::Call> expected{update, noteOn, render, update, render, update, render};
    CHECK(first.calls == expected);
}

TEST_CASE("prepare_reaches_every_instrument")
{
    beatrix::Engine engine;
    FakeInstrument& first = addFake(engine, 0);

    // Before prepare() an instrument gets the defaults of StepClock: 44.1 kHz and 512 samples.
    CHECK(first.preparedSampleRate == 44100.0);
    CHECK(first.preparedMaximumBlockSize == 512);
    CHECK(first.prepareCalls == 1);

    engine.prepare(48000.0, 256);
    CHECK(first.preparedSampleRate == 48000.0);
    CHECK(first.preparedMaximumBlockSize == 256);
    CHECK(first.prepareCalls == 2);

    // An instrument added after prepare() is prepared right away.
    FakeInstrument& second = addFake(engine, 1);
    CHECK(second.preparedSampleRate == 48000.0);
    CHECK(second.preparedMaximumBlockSize == 256);
    CHECK(second.prepareCalls == 1);

    engine.prepare(44100.0, 128);
    CHECK(first.preparedSampleRate == 44100.0);
    CHECK(first.preparedMaximumBlockSize == 128);
    CHECK(first.prepareCalls == 3);
    CHECK(second.preparedSampleRate == 44100.0);
    CHECK(second.preparedMaximumBlockSize == 128);
    CHECK(second.prepareCalls == 2);
}

TEST_CASE("channel_without_instrument_is_skipped")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    project.channel(1).pattern().setStep(0, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 1); // channel 0 has no instrument
    engine.play();

    renderBlocks(engine, 2);

    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{0});
}

TEST_CASE("instruments_beyond_the_project_channels_are_ignored")
{
    beatrix::Project project;
    REQUIRE(project.removeChannel(7)); // 7 channels are left
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& last = addFake(engine, 6, 0.25F);
    FakeInstrument& beyond = addFake(engine, 7, 0.5F);
    engine.play();
    juce::AudioBuffer<float> buffer(2, 512);

    engine.render(buffer, 512);

    CHECK_FALSE(last.calls.empty());
    CHECK(beyond.calls.empty());
    CHECK(hasLevel(buffer, 0, 512, centreGain * 0.25F));
}

TEST_CASE("set_instrument_ignores_invalid_channel_index")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& valid = addFake(engine, 0, 0.5F);

    bool negativeDestroyed = false;
    bool tooLargeDestroyed = false;
    engine.setInstrument(-1, std::make_unique<FakeInstrument>(0.25F, &negativeDestroyed));
    engine.setInstrument(beatrix::Project::maxChannels, std::make_unique<FakeInstrument>(0.25F, &tooLargeDestroyed));

    // The engine does not keep them, and the instrument of the valid channel is not touched.
    CHECK(negativeDestroyed);
    CHECK(tooLargeDestroyed);
    engine.play();
    juce::AudioBuffer<float> buffer(2, 512);
    engine.render(buffer, 512);
    CHECK(valid.noteOnSamples() == std::vector<std::int64_t>{0});
    CHECK(hasLevel(buffer, 0, 512, centreGain * 0.5F));
}

TEST_CASE("replacing_an_instrument_uses_the_new_one")
{
    beatrix::Project project;
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);

    SECTION("the_new_instrument_plays_and_the_old_one_is_destroyed")
    {
        project.channel(0).pattern().setStep(0, true);
        engine.setProject(project);
        bool replacedDestroyed = false;
        engine.setInstrument(0, std::make_unique<FakeInstrument>(0.0F, &replacedDestroyed));
        FakeInstrument& replacement = addFake(engine, 0);
        CHECK(replacedDestroyed);

        engine.play();
        renderBlocks(engine, 1);

        CHECK(replacement.noteOnSamples() == std::vector<std::int64_t>{0});
    }

    SECTION("an_open_gate_is_not_closed_on_the_new_instrument")
    {
        project.channel(0).pattern().setStep(1, true);
        engine.setProject(project);
        addFake(engine, 0);
        engine.play();
        renderBlocks(engine, 14); // 7168 samples: the gate of step 1 is open
        engine.stop();

        FakeInstrument& replacement = addFake(engine, 0);
        renderBlocks(engine, 1); // a stopped block closes the open gates and resets every instrument

        CHECK(replacement.notes.empty());
        CHECK(replacement.calls == std::vector<FakeInstrument::Call>{FakeInstrument::Call::reset});
    }

    SECTION("removing_an_instrument_with_an_open_gate_does_not_break_the_engine")
    {
        project.channel(0).pattern().setStep(1, true);
        engine.setProject(project);
        bool removedDestroyed = false;
        engine.setInstrument(0, std::make_unique<FakeInstrument>(0.0F, &removedDestroyed));
        engine.play();
        renderBlocks(engine, 14); // 7168 samples: the gate of step 1 is open
        engine.stop();

        engine.setInstrument(0, nullptr);
        renderBlocks(engine, 1);
        CHECK_FALSE(engine.isPlaying());

        // The audio thread never frees an instrument; the next change on the message thread does.
        engine.setProject(project);
        CHECK(removedDestroyed);
    }
}

TEST_CASE("pattern_wraps_at_the_projects_step_count")
{
    // 120 BPM at 48 kHz: a step is 6000 samples, so a 24 step loop is 144000 samples.
    beatrix::Project project;
    REQUIRE(project.setStepCount(24));
    project.channel(0).pattern().setStep(0, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 282); // 144384 samples

    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{0, 144000});
}

TEST_CASE("steps_beyond_the_step_count_are_not_played")
{
    beatrix::Project project;
    project.setStepCount(64);
    project.channel(0).pattern().setStep(0, true);
    project.channel(0).pattern().setStep(20, true);
    project.channel(0).pattern().setStep(63, true);
    REQUIRE(project.setStepCount(16));
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();

    renderBlocks(engine, 190); // 97280 samples: two loops of 96000

    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{0, 96000});
}

TEST_CASE("steps_beyond_the_old_step_count_play_when_the_pattern_gets_longer")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(40, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0);
    engine.play();
    renderBlocks(engine, 190);
    REQUIRE(fake.noteOnSamples().empty());

    project.setStepCount(64);
    engine.setProject(project);
    renderBlocks(engine, 470); // 337920 samples in all

    // The second 16 step loop started at 96000; the clock goes on to step 40, which starts 40 steps after it.
    CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{336000});
}

TEST_CASE("playhead_follows_the_step_count")
{
    beatrix::Project project;
    project.setStepCount(24);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    engine.play();

    renderBlocks(engine, 270); // 138240 samples: step 23 started at 138000
    CHECK(engine.playheadStep() == 23);

    renderBlocks(engine, 12); // 144384 samples: the loop starts again at 144000
    CHECK(engine.playheadStep() == 0);
}
