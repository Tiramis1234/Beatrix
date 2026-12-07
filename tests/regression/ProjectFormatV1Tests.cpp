#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectFile.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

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
