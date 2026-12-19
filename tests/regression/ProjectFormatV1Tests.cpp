#include <beatrix/model/Pattern.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectFile.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <initializer_list>

namespace
{
beatrix::Channel expectedChannel(const juce::String& name, std::initializer_list<int> stepsOn)
{
    beatrix::Channel channel;
    channel.setName(name);
    for (const int step : stepsOn)
    {
        channel.pattern().setStep(step, true);
    }
    return channel;
}

// True when exactly the given steps of the 64 are on.
bool onlyStepsOn(const beatrix::Pattern& pattern, std::initializer_list<int> stepsOn)
{
    for (int step = 0; step < beatrix::maxStepsPerPattern; ++step)
    {
        if (pattern.isStepOn(step) != (std::ranges::find(stepsOn, step) != stepsOn.end()))
        {
            return false;
        }
    }
    return true;
}

beatrix::Project loadFixture(const char* name)
{
    const auto fixture = juce::File(BEATRIX_FIXTURES_DIR).getChildFile(name);
    const auto result = beatrix::loadProjectJson(fixture.loadFileAsString(), fixture,
                                                 [](const juce::File& /*sample*/) { return true; });
    REQUIRE(result.project.has_value());
    return result.project.value_or(beatrix::Project{});
}
} // namespace

// Format version 1 files exist on users' disks: every later Beatrix has to read this one the same way.
TEST_CASE("format_v1_fixture_loads")
{
    const auto fixture = juce::File(BEATRIX_FIXTURES_DIR).getChildFile("format-v1.btx");
    REQUIRE(fixture.existsAsFile());

    const auto result = beatrix::loadProjectJson(fixture.loadFileAsString(), fixture,
                                                 [](const juce::File& /*sample*/) { return true; });

    INFO(result.error);
    REQUIRE(result.project.has_value());
    CHECK(result.warnings.isEmpty());
    const auto project = result.project.value_or(beatrix::Project{});
    CHECK(project.tempo() == 137.5);
    CHECK(project.master() == beatrix::MixerTrack{.volumeDb = -6.0F, .pan = 0.25F, .mute = false, .solo = false});
    REQUIRE(project.channelCount() == 2);

    auto kick = expectedChannel("Kick", {0, 4, 8, 12});
    const auto sample = fixture.getParentDirectory().getChildFile("samples").getChildFile("kick.wav");
    kick.setSampler({.samplePath = sample.getFullPathName(), .gainDb = -3.0F});
    kick.setMixer({.volumeDb = -12.0F, .pan = -0.5F, .mute = true, .solo = false});
    CHECK(project.channel(0) == kick);
}

TEST_CASE("format_v1_fixture_keeps_the_second_channel")
{
    const auto project = loadFixture("format-v1.btx");
    REQUIRE(project.channelCount() == 2);

    auto bass = expectedChannel("Bass", {2, 15});
    bass.setInstrument(beatrix::InstrumentType::synth);
    bass.setSynth({.waveform = beatrix::Waveform::square,
                   .attackMs = 12.0F,
                   .decayMs = 340.0F,
                   .sustain = 0.25F,
                   .releaseMs = 780.0F,
                   .cutoffHz = 1200.0F,
                   .resonance = 0.5F,
                   .gainDb = -3.0F,
                   .note = 36});
    bass.setMixer({.volumeDb = 3.0F, .pan = 0.75F, .mute = false, .solo = true});
    CHECK(project.channel(1) == bass);
}

TEST_CASE("v1_file_loads_with_16_steps")
{
    const auto fixture = juce::File(BEATRIX_FIXTURES_DIR).getChildFile("format-v1.btx");
    const auto project = loadFixture("format-v1.btx");

    CHECK(project.stepCount() == 16);
    for (int step = 16; step < beatrix::maxStepsPerPattern; ++step)
    {
        CHECK_FALSE(project.channel(0).pattern().isStepOn(step));
        CHECK_FALSE(project.channel(1).pattern().isStepOn(step));
    }

    // Saving it writes the current format, and that reads back the same project.
    const auto saved = beatrix::saveProjectJson(project, fixture);
    const auto reloaded = beatrix::loadProjectJson(saved, fixture, [](const juce::File& /*sample*/) { return true; });
    REQUIRE(reloaded.project.has_value());
    CHECK(reloaded.project.value_or(beatrix::Project{}) == project);
}

// Format version 2 (#172): the step count, and every step of the pattern, hidden ones too.
TEST_CASE("format_v2_fixture_loads")
{
    const auto fixture = juce::File(BEATRIX_FIXTURES_DIR).getChildFile("format-v2.btx");
    REQUIRE(fixture.existsAsFile());

    const auto result = beatrix::loadProjectJson(fixture.loadFileAsString(), fixture,
                                                 [](const juce::File& /*sample*/) { return true; });

    INFO(result.error);
    REQUIRE(result.project.has_value());
    const auto project = result.project.value_or(beatrix::Project{});
    CHECK(project.stepCount() == 32);
    REQUIRE(project.channelCount() == 2);

    auto kick = expectedChannel("Kick", {0, 4, 8, 12, 16, 20, 24, 28, 40});
    const auto sample = fixture.getParentDirectory().getChildFile("samples").getChildFile("kick.wav");
    kick.setSampler({.samplePath = sample.getFullPathName(), .gainDb = -3.0F, .pitchSemitones = 2.5F});
    kick.setMixer({.volumeDb = -12.0F, .pan = -0.5F, .mute = true, .solo = false});
    CHECK(project.channel(0) == kick);
}

TEST_CASE("format_v2_fixture_keeps_hidden_steps")
{
    const auto project = loadFixture("format-v2.btx");

    CHECK(project.stepCount() == 32);
    CHECK(project.channel(1).name() == "Bass");
    CHECK(onlyStepsOn(project.channel(1).pattern(), {2, 15, 33, 63}));
}
