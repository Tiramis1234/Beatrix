#pragma once

#include <beatrix/engine/SampleLoader.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <map>
#include <memory>
#include <utility>

namespace beatrix::test
{
using Files = std::map<juce::String, juce::MemoryBlock>;

// Serves the in-memory files by path; any other path cannot be opened.
inline StreamOpener openerFor(Files files)
{
    return [shared = std::make_shared<const Files>(std::move(files))](
               const juce::String& path) -> std::unique_ptr<juce::InputStream>
    {
        const auto file = shared->find(path);
        if (file == shared->end())
        {
            return nullptr;
        }
        return std::make_unique<juce::MemoryInputStream>(file->second, true);
    };
}

// A 24-bit WAV file holding the audio.
inline juce::MemoryBlock wavFile(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    juce::MemoryBlock block;
    juce::WavAudioFormat format;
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
} // namespace beatrix::test
