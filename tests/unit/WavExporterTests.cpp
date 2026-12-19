#include <beatrix/engine/WavExporter.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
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

// A stream that cannot be written, like a full disk.
class FailingStream final : public juce::OutputStream
{
public:
    void flush() override
    {
    }

    bool setPosition(juce::int64 /*newPosition*/) override
    {
        return false;
    }

    juce::int64 getPosition() override
    {
        return 0;
    }

    bool write(const void* /*data*/, size_t /*numBytes*/) override
    {
        return false;
    }
};

// A mono sample: level for loudLength samples, then quietLevel for quietLength more.
std::shared_ptr<const juce::AudioBuffer<float>> twoLevelSample(int loudLength, int quietLength, float quietLevel)
{
    auto buffer = std::make_shared<juce::AudioBuffer<float>>(1, loudLength + quietLength);
    buffer->clear();
    juce::FloatVectorOperations::fill(buffer->getWritePointer(0), 0.5F, loudLength);
    juce::FloatVectorOperations::fill(buffer->getWritePointer(0, loudLength), quietLevel, quietLength);
    return buffer;
}

// Runs the export and counts the progress calls; the export is cancelled at call cancelAt.
struct Cancelled
{
    bool succeeded;
    int calls;
};

Cancelled runUntil(beatrix::WavExporter& exporter, int cancelAt)
{
    juce::MemoryOutputStream out;
    int calls = 0;
    const auto onProgress = [&calls, cancelAt](float /*progress*/)
    {
        ++calls;
        return calls < cancelAt;
    };
    const bool succeeded = exporter.run(out, onProgress);
    return {.succeeded = succeeded, .calls = calls};
}

// 300 BPM at 44.1 kHz: a step is exactly 2205 samples, a loop of 16 steps 35280. The tail is rendered in blocks of
// 512 samples.
constexpr double fastTempo = 300.0;
constexpr int fastLoop = 35280;
constexpr int tailBlock = 512;
constexpr beatrix::WavExportSettings oneFastLoop{.sampleRate = 44100.0, .loops = 1};
} // namespace

TEST_CASE("export_writes_24_bit_pcm")
{
    const auto exported = exportProject(firstStepProject(fastTempo), {}, oneFastLoop);

    CHECK(exported.succeeded);
    CHECK(exported.bitsPerSample == 24);
    CHECK_FALSE(exported.usesFloatingPoint);
    CHECK(exported.channels == 2);
}

TEST_CASE("export_uses_the_chosen_sample_rate")
{
    CHECK(exportProject(firstStepProject(fastTempo), {}, oneFastLoop).sampleRate == 44100.0);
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
    // A silent project has no tail.
    CHECK(exportProject(firstStepProject(fastTempo), {}, {.sampleRate = 44100.0, .loops = 2}).length ==
          std::int64_t{2} * fastLoop);

    // 133.7 BPM at 48 kHz: a step is 5385.19... samples, so step 32 starts on sample ceil(32 * 5385.19...).
    constexpr double tempo = 133.7;
    const double stepLength = 48000.0 * 60.0 / tempo / 4.0;
    const auto loopEnd = static_cast<std::int64_t>(std::ceil(32.0 * stepLength));
    const auto exported =
        exportProject(firstStepProject(tempo), {constantSample(1, 1.0F)}, {.sampleRate = 48000.0, .loops = 2});
    CHECK(exported.length == loopEnd);
    CHECK(onsets(exported.audio, 0.1F) == 2); // step 1 of each loop, and not of a third one
}

TEST_CASE("no_loops_export_only_the_tail")
{
    CHECK(exportProject(firstStepProject(fastTempo), {}, {.sampleRate = 44100.0, .loops = 0}).length == 0);
    CHECK(exportProject(firstStepProject(fastTempo), {}, {.sampleRate = 44100.0, .loops = -1}).length == 0);
}

TEST_CASE("tail_stops_below_minus_90_db")
{
    // One loop at 300 BPM; the sample starts at sample 0 and plays on past the loop's end.
    const auto lengthWith = [](const std::shared_ptr<const juce::AudioBuffer<float>>& sample)
    { return exportProject(firstStepProject(fastTempo), {sample}, oneFastLoop).length; };

    // Sounds for 3000 samples past the loop: the sixth tail block still sounds, the seventh is silent.
    CHECK(lengthWith(constantSample(fastLoop + 3000, 0.5F)) == fastLoop + (6 * tailBlock));
    // About −94 dB from 1000 samples past the loop on: the second block ends the tail.
    CHECK(lengthWith(twoLevelSample(fastLoop + 1000, 20000, 2.0e-5F)) == fastLoop + (2 * tailBlock));
    // −80 dB from 1000 samples past the loop on, until 4000: still part of the tail.
    CHECK(lengthWith(twoLevelSample(fastLoop + 1000, 3000, 1.0e-4F)) == fastLoop + (8 * tailBlock));
}

TEST_CASE("tail_is_capped_at_5_seconds")
{
    const auto exported =
        exportProject(firstStepProject(fastTempo), {constantSample(fastLoop + (6 * 44100), 0.5F)}, oneFastLoop);

    CHECK(exported.length == fastLoop + (5 * 44100));
}

TEST_CASE("cancel_stops_the_export")
{
    // During the loops: nothing is rendered after the cancel.
    beatrix::WavExporter loops(firstStepProject(fastTempo), {}, {.sampleRate = 44100.0, .loops = 4});
    const auto inLoops = runUntil(loops, 1);
    CHECK_FALSE(inLoops.succeeded);
    CHECK(inLoops.calls == 1);

    // During the tail: the loop is 69 blocks of 512 and the 70th ends it; the tail sounds for 6 more blocks.
    beatrix::WavExporter tail(firstStepProject(fastTempo), {constantSample(fastLoop + 3000, 0.5F)}, oneFastLoop);
    const auto inTail = runUntil(tail, 72);
    CHECK_FALSE(inTail.succeeded);
    CHECK(inTail.calls == 72);
}

TEST_CASE("progress_rises_from_0_to_1")
{
    beatrix::WavExporter exporter(firstStepProject(fastTempo), {constantSample(fastLoop + 3000, 0.5F)},
                                  {.sampleRate = 44100.0, .loops = 2});
    juce::MemoryOutputStream out;
    std::vector<float> progress;
    const auto onProgress = [&progress](float value)
    {
        progress.push_back(value);
        return true;
    };

    CHECK(exporter.run(out, onProgress));
    REQUIRE(progress.size() > 2);
    CHECK(progress.front() > 0.0F);
    CHECK(std::ranges::is_sorted(progress));
    CHECK(progress.back() == 1.0F);
    CHECK(progress.at(progress.size() - 2) < 1.0F);
}

TEST_CASE("write_error_fails_the_export")
{
    beatrix::WavExporter exporter(firstStepProject(fastTempo), {}, oneFastLoop);
    FailingStream out;
    int calls = 0;
    const auto onProgress = [&calls](float /*progress*/)
    {
        ++calls;
        return true;
    };

    CHECK_FALSE(exporter.run(out, onProgress));
    CHECK(calls == 0);
}

TEST_CASE("synth_channels_play_their_tone")
{
    auto project = firstStepProject(fastTempo);
    project.channel(0).setInstrument(beatrix::InstrumentType::synth);
    const auto exported = exportProject(project, {constantSample(fastLoop, 0.5F)}, oneFastLoop);

    // The synth plays its note on step 1; the sample given for the channel is not used.
    CHECK(exported.audio.getMagnitude(0, 0, 2205) > 0.01F);
    CHECK(exported.audio.getMagnitude(0, 2205 * 4, 2205 * 12) < 0.01F);
}

TEST_CASE("export_length_follows_step_count")
{
    for (const int stepCount : {24, 32, 64})
    {
        INFO("step count " << stepCount);
        // 133.7 BPM at 48 kHz: the loop ends where step loops * stepCount starts, as the engine's clock places it.
        constexpr double tempo = 133.7;
        const double stepLength = 48000.0 * 60.0 / tempo / 4.0;
        const auto loopEnd = static_cast<std::int64_t>(std::ceil(2.0 * stepCount * stepLength));
        auto project = firstStepProject(tempo);
        REQUIRE(project.setStepCount(stepCount));

        const auto exported = exportProject(project, {constantSample(1, 1.0F)}, {.sampleRate = 48000.0, .loops = 2});

        CHECK(exported.length == loopEnd);
        CHECK(onsets(exported.audio, 0.1F) == 2); // step 1 of each loop, and not of a third one
    }
}

TEST_CASE("export_plays_the_steps_up_to_the_step_count_only")
{
    auto project = firstStepProject(fastTempo);
    project.channel(0).pattern().setStep(20, true); // beyond the 16 steps
    project.channel(0).pattern().setStep(63, true);

    const auto exported = exportProject(project, {constantSample(1, 1.0F)}, {.sampleRate = 44100.0, .loops = 2});

    CHECK(exported.length == std::int64_t{2} * fastLoop);
    CHECK(onsets(exported.audio, 0.1F) == 2);
}
