#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <functional>
#include <memory>

namespace beatrix
{
// Opens the file at the given path, or returns null when it cannot be opened. Injected so tests run without the
// real filesystem.
using StreamOpener = std::function<std::unique_ptr<juce::InputStream>(const juce::String& path)>;

struct SampleLoadResult
{
    std::shared_ptr<const juce::AudioBuffer<float>> audio; // null on error
    juce::String error;                                    // set on error
};

// Reads a WAV, AIFF or FLAC file into memory at the engine sample rate, ready for SamplerInstrument::setSample.
// Mono stays mono; a file with more than two channels keeps its first two.
class SampleLoader
{
public:
    explicit SampleLoader(StreamOpener open);
    [[nodiscard]] SampleLoadResult load(const juce::String& path, double targetSampleRate) const;

private:
    StreamOpener openStream;
};
} // namespace beatrix
