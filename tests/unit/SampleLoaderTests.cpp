#include <beatrix/engine/SampleLoader.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace
{
using Files = std::map<juce::String, juce::MemoryBlock>;

// Serves the in-memory files by path; any other path cannot be opened.
beatrix::StreamOpener openerFor(Files files)
{
    // Shared so copies of the opener do not copy the files.
    return [files = std::make_shared<const Files>(std::move(files))](
               const juce::String& path) -> std::unique_ptr<juce::InputStream>
    {
        const auto file = files->find(path);
        if (file == files->end())
        {
            return nullptr;
        }
        return std::make_unique<juce::MemoryInputStream>(file->second, true);
    };
}

// Channel c, frame i holds (i + 1) / 256 times (c + 1), so every frame and channel is told apart. Stays below 1 for
// two channels of up to 127 frames, so the file does not clip.
juce::AudioBuffer<float> rampAudio(int channels, int length)
{
    juce::AudioBuffer<float> audio(channels, length);
    for (int channel = 0; channel < channels; ++channel)
    {
        for (int i = 0; i < length; ++i)
        {
            audio.setSample(channel, i, static_cast<float>((i + 1) * (channel + 1)) / 256.0F);
        }
    }
    return audio;
}

juce::MemoryBlock encode(juce::AudioFormat& format, const juce::AudioBuffer<float>& audio, double sampleRate)
{
    juce::MemoryBlock block;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream>(block, false);
    auto writer = format.createWriterFor(stream, juce::AudioFormatWriterOptions{}
                                                     .withSampleRate(sampleRate)
                                                     .withNumChannels(audio.getNumChannels())
                                                     .withBitsPerSample(24));
    REQUIRE(writer != nullptr);
    REQUIRE(writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples()));
    writer.reset(); // finishes the file
    return block;
}

juce::MemoryBlock wav(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    juce::WavAudioFormat format;
    return encode(format, audio, sampleRate);
}

// Every sample of the first channels of expected matches the loaded audio within 24-bit precision.
void checkSamplesMatch(const juce::AudioBuffer<float>& loaded, const juce::AudioBuffer<float>& expected)
{
    REQUIRE(loaded.getNumSamples() == expected.getNumSamples());
    for (int channel = 0; channel < loaded.getNumChannels(); ++channel)
    {
        for (int i = 0; i < loaded.getNumSamples(); ++i)
        {
            CHECK(loaded.getSample(channel, i) == Catch::Approx(expected.getSample(channel, i)).margin(1.0e-5));
        }
    }
}

// The file loads without an error, with the expected channel count and samples.
void checkLoads(const beatrix::SampleLoader& loader, const juce::String& path, const juce::AudioBuffer<float>& expected)
{
    INFO(path);
    const auto result = loader.load(path, 48000.0);
    REQUIRE(result.audio != nullptr);
    CHECK(result.error.isEmpty());
    CHECK(result.audio->getNumChannels() == expected.getNumChannels());
    checkSamplesMatch(*result.audio, expected);
}
} // namespace

TEST_CASE("loads_wav_aiff_and_flac")
{
    juce::WavAudioFormat wavFormat;
    juce::AiffAudioFormat aiffFormat;
    juce::FlacAudioFormat flacFormat;
    const auto stereo = rampAudio(2, 32);
    const auto mono = rampAudio(1, 32);
    const beatrix::SampleLoader loader(openerFor({
        {"stereo.wav", encode(wavFormat, stereo, 48000.0)},
        {"stereo.aiff", encode(aiffFormat, stereo, 48000.0)},
        {"stereo.flac", encode(flacFormat, stereo, 48000.0)},
        {"mono.wav", encode(wavFormat, mono, 48000.0)},
    }));

    checkLoads(loader, "stereo.wav", stereo);
    checkLoads(loader, "stereo.aiff", stereo);
    checkLoads(loader, "stereo.flac", stereo);
    checkLoads(loader, "mono.wav", mono); // mono is kept mono
}

TEST_CASE("keeps_the_first_two_channels_of_a_multichannel_file")
{
    const auto audio = rampAudio(3, 16);
    const beatrix::SampleLoader loader(openerFor({{"surround.wav", wav(audio, 48000.0)}}));

    const auto result = loader.load("surround.wav", 48000.0);

    REQUIRE(result.audio != nullptr);
    CHECK(result.audio->getNumChannels() == 2);
    checkSamplesMatch(*result.audio, audio);
}

TEST_CASE("resamples_to_the_target_rate")
{
    const auto audio = rampAudio(2, 100);
    const beatrix::SampleLoader loader(openerFor({{"slow.wav", wav(audio, 24000.0)}, {"cd.wav", wav(audio, 44100.0)}}));

    SECTION("doubling the rate doubles the length and keeps the shape")
    {
        const auto result = loader.load("slow.wav", 48000.0);

        REQUIRE(result.audio != nullptr);
        REQUIRE(result.audio->getNumSamples() == 200);
        REQUIRE(result.audio->getNumChannels() == 2);
        // Output frame 100 is input time 50, where the ramp is 51 / 256; the interpolator may lag a few frames.
        CHECK(result.audio->getSample(0, 100) == Catch::Approx(51.0F / 256.0F).margin(3.0 / 256.0));
        CHECK(result.audio->getSample(1, 100) == Catch::Approx(102.0F / 256.0F).margin(6.0 / 256.0));
    }

    SECTION("the length is rounded to the nearest frame")
    {
        const auto result = loader.load("cd.wav", 48000.0); // 100 * 48000 / 44100 = 108.84

        REQUIRE(result.audio != nullptr);
        CHECK(result.audio->getNumSamples() == 109);
    }
}

TEST_CASE("keeps_the_sample_rate_when_it_already_matches")
{
    const auto audio = rampAudio(2, 64);
    const beatrix::SampleLoader loader(openerFor({{"kick.wav", wav(audio, 44100.0)}}));

    const auto result = loader.load("kick.wav", 44100.0);

    REQUIRE(result.audio != nullptr);
    checkSamplesMatch(*result.audio, audio);
}

TEST_CASE("missing_file_reports_an_error")
{
    const beatrix::SampleLoader loader(openerFor({}));

    const auto result = loader.load("samples/missing.wav", 48000.0);

    CHECK(result.audio == nullptr);
    CHECK(result.error.contains("samples/missing.wav"));
    CHECK(result.error.containsIgnoreCase("cannot open"));
}

TEST_CASE("unreadable_file_reports_an_error")
{
    const std::string garbage = "this is not audio at all";
    const beatrix::SampleLoader loader(openerFor({{"notes.wav", juce::MemoryBlock(garbage.data(), garbage.size())}}));

    const auto result = loader.load("notes.wav", 48000.0);

    CHECK(result.audio == nullptr);
    CHECK(result.error.contains("notes.wav"));
    CHECK(result.error.containsIgnoreCase("not a supported audio file"));
}
