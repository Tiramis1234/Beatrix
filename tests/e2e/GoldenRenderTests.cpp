#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <algorithm>

#include "GoldenRender.h"

namespace
{
using beatrix::e2e::decodeWav;
using beatrix::e2e::loadProjectFile;
using beatrix::e2e::maxDifference;
using beatrix::e2e::renderProject;

const juce::File e2eDirectory{BEATRIX_E2E_DIR};
const juce::File goldenProject = e2eDirectory.getChildFile("projects/golden.btx");
const juce::File goldenWav = e2eDirectory.getChildFile("golden/golden.wav");

beatrix::Project loadGoldenProject()
{
    auto loaded = loadProjectFile(goldenProject);
    INFO(loaded.error);
    REQUIRE(loaded.project.has_value());
    // The REQUIRE above has stopped the test if the project is missing; value_or keeps clang-tidy from asking again.
    return loaded.project.value_or(beatrix::Project{});
}

juce::AudioBuffer<float> constantBuffer(int channels, int samples, float level)
{
    juce::AudioBuffer<float> buffer(channels, samples);
    for (int channel = 0; channel < channels; ++channel)
    {
        juce::FloatVectorOperations::fill(buffer.getWritePointer(channel), level, samples);
    }
    return buffer;
}

// The golden file, which the tests never write (see scripts/render-golden.sh).
beatrix::e2e::DecodedWav readGolden()
{
    juce::MemoryBlock bytes;
    INFO("Missing " << goldenWav.getFullPathName() << "; run scripts/render-golden.sh");
    REQUIRE(goldenWav.loadFileAsData(bytes));
    auto golden = decodeWav(bytes);
    INFO(golden.error);
    REQUIRE(golden.error.isEmpty());
    return golden;
}
} // namespace

TEST_CASE("golden_project_uses_sampler_and_synth_channels")
{
    auto project = loadGoldenProject();

    int samplers = 0;
    int synths = 0;
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        const bool sampler = project.channel(channel).instrument() == beatrix::InstrumentType::sampler;
        (sampler ? samplers : synths) += 1;
    }
    CHECK(samplers >= 1);
    CHECK(synths >= 1);
}

TEST_CASE("golden_project_renders_within_tolerance")
{
    const auto rendered = renderProject(loadGoldenProject());
    INFO(rendered.error);
    REQUIRE(rendered.error.isEmpty());
    const auto actual = decodeWav(rendered.wav);
    REQUIRE(actual.error.isEmpty());
    const auto golden = readGolden();

    CHECK(actual.sampleRate == golden.sampleRate);
    REQUIRE(actual.audio.getNumChannels() == golden.audio.getNumChannels());
    CHECK(maxDifference(actual.audio, golden.audio) <= beatrix::e2e::tolerance);
}

TEST_CASE("golden_render_is_audible_and_covers_every_loop")
{
    const auto golden = readGolden();

    CHECK(golden.sampleRate == beatrix::e2e::renderSampleRate);
    CHECK(golden.audio.getNumChannels() == 2);
    CHECK(golden.audio.getMagnitude(0, golden.audio.getNumSamples()) > 0.2F);
    // 2 loops of 16 steps at 150 BPM are 3.2 s long, and the tail comes after them.
    CHECK(golden.audio.getNumSamples() >
          static_cast<int>(3.2 * beatrix::e2e::renderSampleRate * beatrix::e2e::renderLoops / 2.0));
}

TEST_CASE("changed_project_does_not_match_golden")
{
    auto project = loadGoldenProject();
    project.channel(0).pattern().toggleStep(1);

    const auto rendered = renderProject(project);
    REQUIRE(rendered.error.isEmpty());
    const auto actual = decodeWav(rendered.wav);
    REQUIRE(actual.error.isEmpty());

    CHECK(maxDifference(actual.audio, readGolden().audio) > beatrix::e2e::tolerance);
}

TEST_CASE("changed_gain_does_not_match_golden")
{
    auto project = loadGoldenProject();
    auto mixer = project.channel(1).mixer();
    mixer.volumeDb += 0.5F;
    project.channel(1).setMixer(mixer);

    const auto rendered = renderProject(project);
    REQUIRE(rendered.error.isEmpty());
    const auto actual = decodeWav(rendered.wav);
    REQUIRE(actual.error.isEmpty());

    CHECK(maxDifference(actual.audio, readGolden().audio) > beatrix::e2e::tolerance);
}

TEST_CASE("equal_audio_has_no_difference")
{
    CHECK(maxDifference(constantBuffer(2, 100, 0.25F), constantBuffer(2, 100, 0.25F)) == 0.0F);
}

TEST_CASE("difference_is_the_largest_sample_error_of_any_channel")
{
    auto a = constantBuffer(2, 100, 0.5F);
    auto b = constantBuffer(2, 100, 0.5F);
    b.setSample(0, 10, 0.4F);  // 0.1 off
    b.setSample(1, 99, 0.25F); // 0.25 off, in the other channel and at the last sample
    b.setSample(1, 0, 0.75F);  // 0.25 off, at the first sample

    CHECK(maxDifference(a, b) == 0.25F);
    CHECK(maxDifference(b, a) == 0.25F);
}

TEST_CASE("shorter_audio_is_compared_as_if_followed_by_silence")
{
    const auto longer = constantBuffer(2, 100, 0.5F);
    const auto shorter = constantBuffer(2, 60, 0.5F);

    // The 40 samples the shorter one lacks are 0.5 against silence.
    CHECK(maxDifference(longer, shorter) == 0.5F);
    CHECK(maxDifference(shorter, longer) == 0.5F);
}

TEST_CASE("a_silent_extra_tail_is_not_a_difference")
{
    auto longer = constantBuffer(2, 100, 0.0F);
    longer.copyFrom(0, 0, constantBuffer(2, 60, 0.5F), 0, 0, 60);
    longer.copyFrom(1, 0, constantBuffer(2, 60, 0.5F), 1, 0, 60);

    CHECK(maxDifference(longer, constantBuffer(2, 60, 0.5F)) == 0.0F);
}

TEST_CASE("missing_project_file_is_an_error")
{
    const auto loaded = loadProjectFile(e2eDirectory.getChildFile("projects/does-not-exist.btx"));

    CHECK_FALSE(loaded.project.has_value());
    CHECK(loaded.error.contains("does-not-exist.btx"));
}

TEST_CASE("invalid_project_file_is_an_error")
{
    const juce::TemporaryFile file{".btx"};
    REQUIRE(file.getFile().replaceWithText("not json"));

    const auto loaded = loadProjectFile(file.getFile());

    CHECK_FALSE(loaded.project.has_value());
    CHECK(loaded.error.isNotEmpty());
}

TEST_CASE("project_with_a_missing_sample_is_an_error")
{
    // The sample path is relative to the project file, so in the temporary directory there is no such file.
    const auto text = goldenProject.loadFileAsString().replace("../../../assets/samples/kick.wav", "missing-kick.wav");
    const juce::TemporaryFile file{".btx"};
    REQUIRE(file.getFile().replaceWithText(text));

    const auto loaded = loadProjectFile(file.getFile());

    CHECK_FALSE(loaded.project.has_value());
    CHECK(loaded.error.contains("missing-kick.wav"));
}

TEST_CASE("render_of_a_project_with_an_unreadable_sample_is_an_error")
{
    auto project = loadGoldenProject();
    beatrix::SamplerParams params;
    params.samplePath = e2eDirectory.getChildFile("projects/nothing.wav").getFullPathName();
    project.channel(0).setSampler(params);

    const auto rendered = renderProject(project);

    CHECK(rendered.error.contains("nothing.wav"));
    CHECK(rendered.wav.getSize() == 0);
}

TEST_CASE("garbage_is_not_a_wav")
{
    const juce::MemoryBlock garbage("not a wav file", 14);

    CHECK(decodeWav(garbage).error.isNotEmpty());
}
