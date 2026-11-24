#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/SampleOverview.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <memory>
#include <utility>
#include <vector>

namespace
{
// The audio as a 24-bit WAV file in memory.
juce::MemoryBlock wavOf(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    juce::MemoryBlock block;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream>(block, false);
    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(stream, juce::AudioFormatWriterOptions{}
                                                     .withSampleRate(sampleRate)
                                                     .withNumChannels(audio.getNumChannels())
                                                     .withBitsPerSample(24));
    REQUIRE(writer != nullptr);
    REQUIRE(writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples()));
    writer.reset(); // finishes the file
    return block;
}

// Serves one file at "sample.wav" and counts how often anything is opened.
struct OneFile
{
    explicit OneFile(juce::MemoryBlock contents) : data(std::move(contents))
    {
    }

    [[nodiscard]] beatrix::StreamOpener opener()
    {
        return [this](const juce::String& path) -> std::unique_ptr<juce::InputStream>
        {
            ++opens;
            if (path != "sample.wav")
            {
                return nullptr;
            }
            return std::make_unique<juce::MemoryInputStream>(data, false);
        };
    }

    juce::MemoryBlock data;
    int opens = 0;
};

void fillRange(juce::AudioBuffer<float>& audio, int channel, int start, int end, float level)
{
    juce::FloatVectorOperations::fill(audio.getWritePointer(channel, start), level, end - start);
}
} // namespace

TEST_CASE("overview_reads_rate_channels_and_length")
{
    juce::AudioBuffer<float> mono(1, 18522); // 0.42 s at 44.1 kHz
    mono.clear();
    OneFile file(wavOf(mono, 44100.0));

    const auto overview = beatrix::readSampleOverview(file.opener(), "sample.wav", 8);

    CHECK(overview.isValid());
    CHECK(overview.sampleRate == 44100.0);
    CHECK(overview.numChannels == 1);
    CHECK(overview.lengthSeconds == Catch::Approx(0.42));
    CHECK(overview.peaks == std::vector<float>(8, 0.0F));
}

TEST_CASE("overview_peaks_hold_the_loudest_sample_of_each_bar")
{
    // Four bars of 100 samples. The second channel is louder in the last bar, and negative.
    juce::AudioBuffer<float> stereo(2, 400);
    stereo.clear();
    fillRange(stereo, 0, 0, 200, 0.5F);
    fillRange(stereo, 0, 200, 400, 0.25F);
    fillRange(stereo, 1, 300, 400, -0.75F);
    stereo.setSample(0, 150, -0.875F); // a single loud sample inside the second bar
    OneFile file(wavOf(stereo, 48000.0));

    const auto overview = beatrix::readSampleOverview(file.opener(), "sample.wav", 4);

    CHECK(overview.numChannels == 2);
    REQUIRE(overview.peaks.size() == 4);
    CHECK(overview.peaks.at(0) == Catch::Approx(0.5).margin(1e-6));
    CHECK(overview.peaks.at(1) == Catch::Approx(0.875).margin(1e-6));
    CHECK(overview.peaks.at(2) == Catch::Approx(0.25).margin(1e-6));
    CHECK(overview.peaks.at(3) == Catch::Approx(0.75).margin(1e-6));
}

TEST_CASE("sample_shorter_than_the_bars_leaves_empty_bars_silent")
{
    juce::AudioBuffer<float> mono(1, 2);
    mono.setSample(0, 0, 0.5F);
    mono.setSample(0, 1, 0.25F);
    OneFile file(wavOf(mono, 48000.0));

    const auto overview = beatrix::readSampleOverview(file.opener(), "sample.wav", 4);

    // Bars 0 and 2 have no sample of their own; bars 1 and 3 hold one each.
    CHECK(overview.peaks.size() == 4);
    CHECK(overview.peaks.at(0) == 0.0F);
    CHECK(overview.peaks.at(1) == Catch::Approx(0.5).margin(1e-6));
    CHECK(overview.peaks.at(2) == 0.0F);
    CHECK(overview.peaks.at(3) == Catch::Approx(0.25).margin(1e-6));
}

TEST_CASE("unreadable_or_missing_sample_gives_no_overview")
{
    juce::AudioBuffer<float> mono(1, 100);
    mono.clear();
    OneFile file(wavOf(mono, 44100.0));

    SECTION("empty_path_opens_nothing")
    {
        CHECK_FALSE(beatrix::readSampleOverview(file.opener(), "", 8).isValid());
        CHECK(file.opens == 0);
    }

    SECTION("file_that_cannot_be_opened")
    {
        const auto overview = beatrix::readSampleOverview(file.opener(), "missing.wav", 8);
        CHECK_FALSE(overview.isValid());
        CHECK(overview.peaks.empty());
    }

    SECTION("file_that_is_not_audio")
    {
        file.data = juce::MemoryBlock("not a sound file", 16);
        CHECK_FALSE(beatrix::readSampleOverview(file.opener(), "sample.wav", 8).isValid());
    }
}

TEST_CASE("sample_info_text_shows_rate_channels_and_length")
{
    beatrix::SampleOverview overview;
    overview.sampleRate = 44100.0;
    overview.numChannels = 1;
    overview.lengthSeconds = 0.42;
    CHECK(beatrix::sampleInfoText(overview) ==
          juce::String(juce::CharPointer_UTF8("44.1 kHz \xc2\xb7 mono \xc2\xb7 0.42 s")));

    overview.sampleRate = 48000.0;
    overview.numChannels = 2;
    overview.lengthSeconds = 1.5;
    CHECK(beatrix::sampleInfoText(overview) ==
          juce::String(juce::CharPointer_UTF8("48 kHz \xc2\xb7 stereo \xc2\xb7 1.50 s")));

    overview.numChannels = 4;
    CHECK(beatrix::sampleInfoText(overview).contains(juce::CharPointer_UTF8("\xc2\xb7 4 channels \xc2\xb7")));

    CHECK(beatrix::sampleInfoText({}).isEmpty()); // no sample, no info
}

TEST_CASE("peak_bars_share_the_width_and_centre_on_the_middle")
{
    const juce::Rectangle<float> area(10.0F, 20.0F, 40.0F, 100.0F);

    const auto bars = beatrix::peakBars({1.0F, 0.5F, 0.0F, 1.5F}, area, 2.0F);

    // Four slots of 10, each bar 2 narrower; a peak above 1 is as tall as the area.
    REQUIRE(bars.size() == 4);
    CHECK(bars.at(0) == juce::Rectangle<float>(10.0F, 20.0F, 8.0F, 100.0F));
    CHECK(bars.at(1) == juce::Rectangle<float>(20.0F, 45.0F, 8.0F, 50.0F));
    CHECK(bars.at(2) == juce::Rectangle<float>(30.0F, 70.0F, 8.0F, 0.0F));
    CHECK(bars.at(3) == juce::Rectangle<float>(40.0F, 20.0F, 8.0F, 100.0F));
    CHECK(beatrix::peakBars({}, area, 2.0F).empty());
}

TEST_CASE("overview_peak_holds_a_positive_maximum")
{
    // Silence then a rise to 0.5 in one bar: the bar's lowest sample is 0, its highest 0.5.
    juce::AudioBuffer<float> mono(1, 4);
    mono.clear();
    mono.setSample(0, 3, 0.5F);
    OneFile file(wavOf(mono, 48000.0));

    const auto overview = beatrix::readSampleOverview(file.opener(), "sample.wav", 1);

    REQUIRE(overview.peaks.size() == 1);
    CHECK(overview.peaks.at(0) == Catch::Approx(0.5).margin(1e-6));
}
