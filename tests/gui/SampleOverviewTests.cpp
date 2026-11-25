#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/SampleOverview.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>

#include "support/InMemoryFiles.h"
#include "support/RepaintCounter.h"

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
        const int bucket = i / framesPerBucket;
        const auto level = static_cast<float>(bucket + 1) / static_cast<float>(peakCount);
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

namespace
{
// Part b holds the level (peakCount - b) / peakCount, so the parts get quieter, on the last frame of the part. In the
// odd parts the right channel is the louder one, at the first frame, so a peak is the loudest sample of any channel.
juce::AudioBuffer<float> fallingParts(int framesPerPart)
{
    juce::AudioBuffer<float> audio(2, SampleOverview::peakCount * framesPerPart);
    audio.clear();
    for (int part = 0; part < SampleOverview::peakCount; ++part)
    {
        const auto level = static_cast<float>(SampleOverview::peakCount - part) / static_cast<float>(peakCount);
        const int first = part * framesPerPart;
        const int last = first + framesPerPart - 1;
        if (part % 2 == 0)
        {
            audio.setSample(0, last, level);
        }
        else
        {
            audio.setSample(0, last, level / 2.0F);
            audio.setSample(1, first, -level);
        }
    }
    return audio;
}

bool hasInk(const juce::Image& image, juce::Rectangle<int> area, juce::Colour background)
{
    for (int y = area.getY(); y < area.getBottom(); ++y)
    {
        for (int x = area.getX(); x < area.getRight(); ++x)
        {
            if (image.getPixelAt(x, y) != background)
            {
                return true;
            }
        }
    }
    return false;
}
} // namespace

TEST_CASE("overview_peaks_cover_every_frame_of_their_part")
{
    SampleOverview overview(openerFor({{"falling.wav", wavFile(fallingParts(4), 48000.0)}}));

    overview.setPath("falling.wav");

    REQUIRE(overview.peaks().size() == peakCount);
    for (std::size_t part : {std::size_t{0}, std::size_t{1}, std::size_t{2}, std::size_t{64}, peakCount - 1})
    {
        const double level = static_cast<double>(peakCount - part) / static_cast<double>(peakCount);
        CHECK(overview.peaks().at(part) == Approx(level).margin(tolerance));
    }
}

TEST_CASE("overview_starts_without_a_sample")
{
    const SampleOverview overview(openerFor({}));

    CHECK(overview.info() == "No sample loaded");
    CHECK_FALSE(overview.hasSample());
}

TEST_CASE("overview_forgets_the_sample_when_the_path_is_cleared")
{
    SampleOverview overview(openerFor({{"ramp.wav", wavFile(rampOfBuckets(1), 48000.0)}}));
    overview.setPath("ramp.wav");
    REQUIRE(overview.hasSample());

    overview.setPath("");

    CHECK_FALSE(overview.hasSample());
    CHECK(overview.info() == "No sample loaded");
}

TEST_CASE("overview_of_an_empty_file_says_it_cannot_read_it")
{
    juce::AudioBuffer<float> audio(1, 0);
    SampleOverview overview(openerFor({{"empty.wav", wavFile(audio, 48000.0)}}));

    overview.setPath("empty.wav");

    CHECK_FALSE(overview.hasSample());
    CHECK(overview.info() == "Cannot read the file");
}

TEST_CASE("overview_repaints_when_the_sample_changes")
{
    SampleOverview overview(openerFor({{"ramp.wav", wavFile(rampOfBuckets(1), 48000.0)}}));
    overview.setSize(400, 150);
    overview.setVisible(true); // a hidden component ignores repaint()
    int repaints = 0;
    beatrix::test::countRepaints(overview, repaints);

    overview.setPath("ramp.wav");
    const int afterLoad = repaints;
    overview.setPath("");

    CHECK(afterLoad > 0);
    CHECK(repaints > afterLoad);
}

TEST_CASE("overview_paints_one_bar_per_part_between_the_axis_labels")
{
    // 400 x 150: a 130 px panel above a 20 px axis; the bars fill the panel less 12 px on every side, 376 / 128 =
    // 2.9375 px per part with a 1 px gap, centred on y = 65 and 106 px tall at full scale.
    SampleOverview overview(openerFor({{"ramp.wav", wavFile(rampOfBuckets(1), 48000.0)}}));
    overview.setSize(400, 150);
    overview.setPath("ramp.wav");

    const auto image = overview.createComponentSnapshot(overview.getLocalBounds());

    using beatrix::colours::accent;
    using beatrix::colours::graphite;
    CHECK(image.getPixelAt(200, 5) == graphite);
    CHECK(image.getPixelAt(200, 0) == beatrix::colours::line);
    CHECK(image.getPixelAt(386, 13) == accent);  // the last, loudest bar reaches 1 px below the top padding
    CHECK(image.getPixelAt(386, 117) == accent); // and 1 px above the bottom padding
    CHECK(image.getPixelAt(386, 11) == graphite);
    CHECK(image.getPixelAt(198, 40) == accent); // part 63 is half as loud: from y = 38.5 to 91.5
    CHECK(image.getPixelAt(198, 37) == graphite);
    CHECK(image.getPixelAt(57, 65) == accent);   // part 15 ends at x = 58
    CHECK(image.getPixelAt(58, 65) == graphite); // and the gap before part 16 is the pixel at x = 58
    CHECK(image.getPixelAt(12, 65) != graphite); // the first, quietest part is still 1 px tall
    CHECK(image.getPixelAt(5, 65) == graphite);
    CHECK(hasInk(image, {0, 130, 40, 20}, juce::Colours::transparentBlack));   // "0 ms"
    CHECK(hasInk(image, {340, 130, 60, 20}, juce::Colours::transparentBlack)); // the length
    CHECK_FALSE(hasInk(image, {150, 130, 100, 20}, juce::Colours::transparentBlack));
}

TEST_CASE("overview_without_a_sample_paints_only_why")
{
    SampleOverview overview(openerFor({}));
    overview.setSize(400, 150);

    const auto image = overview.createComponentSnapshot(overview.getLocalBounds());

    CHECK(hasInk(image, {130, 55, 140, 20}, beatrix::colours::graphite)); // "No sample loaded" in the middle
    CHECK_FALSE(hasInk(image, {20, 20, 80, 90}, beatrix::colours::graphite));
    CHECK_FALSE(hasInk(image, {0, 130, 400, 20}, juce::Colours::transparentBlack));
}

namespace
{
// The leftmost column of the right half of the axis that holds any ink: where the length label starts.
int lengthLabelStart(const juce::Image& image)
{
    for (int x = 200; x < 400; ++x)
    {
        if (hasInk(image, {x, 130, 1, 20}, juce::Colours::transparentBlack))
        {
            return x;
        }
    }
    return 400;
}

int lengthLabelStartFor(int frames)
{
    juce::AudioBuffer<float> audio(1, frames);
    audio.clear();
    SampleOverview overview(openerFor({{"sample.wav", wavFile(audio, 48000.0)}}));
    overview.setSize(400, 150);
    overview.setPath("sample.wav");
    return lengthLabelStart(overview.createComponentSnapshot(overview.getLocalBounds()));
}
} // namespace

TEST_CASE("overview_axis_ends_with_the_length_of_the_sample")
{
    // Right-aligned, "600 ms" (0.6 s) starts further left than "3 ms" (128 frames).
    CHECK(lengthLabelStartFor(28800) < lengthLabelStartFor(128));
    CHECK(lengthLabelStartFor(128) < 400);
}
