#include <beatrix/gui/SampleOverview.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>

#include "support/InMemoryFiles.h"

namespace
{
using beatrix::SampleOverview;
using beatrix::test::openerFor;
using beatrix::test::wavFile;
using Catch::Approx;

constexpr auto peakCount = static_cast<std::size_t>(SampleOverview::peakCount);
constexpr double tolerance = 1e-3; // 24-bit files

// Bucket b of the peaks holds the level (b + 1) / peakCount, the left channel positive and the right negative and
// half as loud, so a peak is the loudest sample of either channel.
juce::AudioBuffer<float> rampOfBuckets(int framesPerBucket)
{
    juce::AudioBuffer<float> audio(2, SampleOverview::peakCount * framesPerBucket);
    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const auto level = static_cast<float>((i / framesPerBucket) + 1) / static_cast<float>(peakCount);
        audio.setSample(0, i, (i % framesPerBucket) == 0 ? level : 0.0F);
        audio.setSample(1, i, -level / 2.0F);
    }
    return audio;
}
} // namespace

TEST_CASE("overview_reads_the_format_and_length_of_the_file")
{
    juce::AudioBuffer<float> audio(1, 18522); // 0.42 s at 44.1 kHz
    audio.clear();
    SampleOverview overview(openerFor({{"snare.wav", wavFile(audio, 44100.0)}}));

    overview.setPath("snare.wav");

    CHECK(overview.hasSample());
    CHECK(overview.info() == juce::String::fromUTF8("44.1 kHz \xc2\xb7 mono \xc2\xb7 0.42 s"));
    CHECK(overview.lengthSeconds() == Approx(0.42));
}

TEST_CASE("overview_peaks_are_the_loudest_sample_of_each_part")
{
    SampleOverview overview(openerFor({{"ramp.wav", wavFile(rampOfBuckets(4), 48000.0)}}));

    overview.setPath("ramp.wav");

    REQUIRE(overview.peaks().size() == peakCount);
    CHECK(overview.peaks().front() == Approx(1.0 / static_cast<double>(peakCount)).margin(tolerance));
    CHECK(overview.peaks().at(63) == Approx(64.0 / static_cast<double>(peakCount)).margin(tolerance));
    CHECK(overview.peaks().back() == Approx(1.0).margin(tolerance));
}

TEST_CASE("overview_of_an_empty_path_has_no_sample")
{
    SampleOverview overview(openerFor({}));

    overview.setPath("");

    CHECK_FALSE(overview.hasSample());
    CHECK(overview.info() == "No sample loaded");
    CHECK(overview.peaks().empty());
    CHECK(overview.lengthSeconds() == 0.0);
}

TEST_CASE("overview_of_a_missing_or_unreadable_file_says_so")
{
    juce::MemoryBlock notAudio("not audio", 9);
    SampleOverview overview(openerFor({{"text.wav", notAudio}}));

    for (const auto* path : {"missing.wav", "text.wav"})
    {
        overview.setPath(path);

        CHECK_FALSE(overview.hasSample());
        CHECK(overview.info() == "Cannot read the file");
        CHECK(overview.peaks().empty());
    }
}

TEST_CASE("overview_forgets_the_old_sample_when_the_path_changes")
{
    SampleOverview overview(openerFor({{"ramp.wav", wavFile(rampOfBuckets(1), 48000.0)}}));
    overview.setPath("ramp.wav");
    REQUIRE(overview.hasSample());

    overview.setPath("missing.wav");

    CHECK(overview.peaks().empty());
    CHECK(overview.lengthSeconds() == 0.0);
}

TEST_CASE("overview_of_a_file_shorter_than_the_peaks_spreads_its_samples")
{
    juce::AudioBuffer<float> audio(1, 4);
    for (int i = 0; i < 4; ++i)
    {
        audio.setSample(0, i, 0.5F);
    }
    SampleOverview overview(openerFor({{"short.wav", wavFile(audio, 48000.0)}}));

    overview.setPath("short.wav");

    REQUIRE(overview.peaks().size() == peakCount);
    for (const float peak : overview.peaks())
    {
        CHECK(peak == Approx(0.5).margin(tolerance));
    }
}

TEST_CASE("overview_paints_with_and_without_a_sample")
{
    SampleOverview overview(openerFor({{"ramp.wav", wavFile(rampOfBuckets(1), 48000.0)}}));
    overview.setSize(400, 150);

    overview.setPath("");
    const auto empty = overview.createComponentSnapshot(overview.getLocalBounds());
    overview.setPath("ramp.wav");
    const auto drawn = overview.createComponentSnapshot(overview.getLocalBounds());

    // The last bar is full height in the middle of the drawing area.
    CHECK(empty.getPixelAt(398, 60) != drawn.getPixelAt(398, 60));
}
