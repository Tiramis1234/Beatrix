#include <beatrix/engine/WavExporter.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace
{
using Samples = std::vector<std::shared_ptr<const juce::AudioBuffer<float>>>;

// What a test reads back from the exported file.
struct Exported
{
    bool succeeded = false;
    double sampleRate = 0.0;
    unsigned int bitsPerSample = 0;
    bool usesFloatingPoint = true;
    int channels = 0;
    std::int64_t length = 0;
    juce::AudioBuffer<float> audio;
};

Exported exportProject(const beatrix::Project& project, Samples samples, beatrix::WavExportSettings settings)
{
    beatrix::WavExporter exporter(project, std::move(samples), settings);
    juce::MemoryBlock file;
    Exported result;
    {
        juce::MemoryOutputStream out(file, false);
        result.succeeded = exporter.run(out, [](float /*progress*/) { return true; });
    }

    juce::WavAudioFormat wav;
    const std::unique_ptr<juce::AudioFormatReader> reader(
        wav.createReaderFor(new juce::MemoryInputStream(file, false), true));
    REQUIRE(reader != nullptr);
    result.sampleRate = reader->sampleRate;
    result.bitsPerSample = reader->bitsPerSample;
    result.usesFloatingPoint = reader->usesFloatingPointData;
    result.channels = static_cast<int>(reader->numChannels);
    result.length = reader->lengthInSamples;
    result.audio.setSize(result.channels, static_cast<int>(result.length));
    reader->read(&result.audio, 0, static_cast<int>(result.length), 0, true, true);
    return result;
}

// A project at the given tempo whose first channel plays step 1 of every loop; the other steps are off.
beatrix::Project firstStepProject(double tempo)
{
    beatrix::Project project;
    project.setTempo(tempo);
    project.channel(0).pattern().setStep(0, true);
    return project;
}

// A mono sample of the given length holding level, then nothing.
std::shared_ptr<const juce::AudioBuffer<float>> constantSample(int length, float level)
{
    auto buffer = std::make_shared<juce::AudioBuffer<float>>(1, length);
    buffer->clear();
    for (int i = 0; i < length; ++i)
    {
        buffer->setSample(0, i, level);
    }
    return buffer;
}

// The number of samples where the left channel rises above threshold after being below it.
int onsets(const juce::AudioBuffer<float>& audio, float threshold)
{
    int count = 0;
    bool above = false;
    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const bool nowAbove = audio.getSample(0, i) > threshold;
        if (nowAbove && !above)
        {
            ++count;
        }
        above = nowAbove;
    }
    return count;
}

// 300 BPM at 44.1 kHz: a step is exactly 2205 samples, a loop of 16 steps 35280.
constexpr double fastTempo = 300.0;
constexpr std::int64_t fastLoop = 35280;
} // namespace

TEST_CASE("export_writes_24_bit_pcm")
{
    const auto exported = exportProject(firstStepProject(fastTempo), {}, {.sampleRate = 44100.0, .loops = 1});

    CHECK(exported.succeeded);
    CHECK(exported.bitsPerSample == 24);
    CHECK_FALSE(exported.usesFloatingPoint);
    CHECK(exported.channels == 2);
}

TEST_CASE("export_uses_the_chosen_sample_rate")
{
    CHECK(exportProject(firstStepProject(fastTempo), {}, {.sampleRate = 44100.0, .loops = 1}).sampleRate == 44100.0);
    CHECK(exportProject(firstStepProject(fastTempo), {}, {.sampleRate = 48000.0, .loops = 1}).sampleRate == 48000.0);
}

TEST_CASE("export_defaults_to_44_1_khz_and_4_loops")
{
    const beatrix::WavExportSettings settings;
    CHECK(settings.sampleRate == 44100.0);
    CHECK(settings.loops == 4);
}

TEST_CASE("length_is_loops_plus_tail")
{
    SECTION("a_silent_project_has_no_tail")
    {
        CHECK(exportProject(firstStepProject(fastTempo), {}, {.sampleRate = 44100.0, .loops = 2}).length ==
              2 * fastLoop);
    }

    SECTION("the_loops_end_where_the_engine_starts_the_next_loop")
    {
        // 133.7 BPM at 48 kHz: a step is 5385.19... samples, so step 32 starts on sample ceil(32 * 5385.19...).
        constexpr double tempo = 133.7;
        const double stepLength = 48000.0 * 60.0 / tempo / 4.0;
        const auto loopEnd = static_cast<std::int64_t>(std::ceil(32.0 * stepLength));
        const auto exported = exportProject(firstStepProject(tempo), {constantSample(1, 1.0F)},
                                            {.sampleRate = 48000.0, .loops = 2});

        CHECK(exported.length == loopEnd);
        CHECK(onsets(exported.audio, 0.1F) == 2); // step 1 of each loop, and not of a third one
    }
}

TEST_CASE("tail_stops_below_minus_90_db")
{
    // One loop at 300 BPM; the sample starts at sample 0 and plays on past the loop's end.
    SECTION("blocks_that_still_sound_are_kept")
    {
        const auto exported = exportProject(firstStepProject(fastTempo), {constantSample(fastLoop + 3000, 0.5F)},
                                            {.sampleRate = 44100.0, .loops = 1});

        // The tail is rendered in blocks of 512: the sixth one still sounds, the seventh is silent.
        CHECK(exported.length == fastLoop + (6 * 512));
    }

    SECTION("a_block_below_minus_90_db_ends_the_tail")
    {
        auto sample = std::make_shared<juce::AudioBuffer<float>>(1, fastLoop + 20000);
        sample->clear();
        for (int i = 0; i < sample->getNumSamples(); ++i)
        {
            // About −94 dB from 1000 samples past the loop on.
            sample->setSample(0, i, i < fastLoop + 1000 ? 0.5F : 2.0e-5F);
        }
        const auto exported = exportProject(firstStepProject(fastTempo), {sample}, {.sampleRate = 44100.0, .loops = 1});

        CHECK(exported.length == fastLoop + (2 * 512));
    }

    SECTION("a_quiet_tail_above_minus_90_db_is_kept")
    {
        auto sample = std::make_shared<juce::AudioBuffer<float>>(1, fastLoop + 4000);
        sample->clear();
        for (int i = 0; i < sample->getNumSamples(); ++i)
        {
            sample->setSample(0, i, i < fastLoop + 1000 ? 0.5F : 1.0e-4F); // −80 dB
        }
        const auto exported = exportProject(firstStepProject(fastTempo), {sample}, {.sampleRate = 44100.0, .loops = 1});

        CHECK(exported.length == fastLoop + (8 * 512));
    }
}

TEST_CASE("tail_is_capped_at_5_seconds")
{
    const auto exported = exportProject(firstStepProject(fastTempo), {constantSample(fastLoop + (6 * 44100), 0.5F)},
                                        {.sampleRate = 44100.0, .loops = 1});

    CHECK(exported.length == fastLoop + (5 * 44100));
}
