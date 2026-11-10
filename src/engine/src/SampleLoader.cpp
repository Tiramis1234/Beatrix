#include <beatrix/engine/SampleLoader.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int maxChannels = 2;

juce::AudioBuffer<float> resample(const juce::AudioBuffer<float>& source, double sourceRate, double targetRate)
{
    const double ratio = sourceRate / targetRate; // input frames per output frame
    const int length = juce::roundToInt(source.getNumSamples() / ratio);
    juce::AudioBuffer<float> resampled(source.getNumChannels(), length);
    for (int channel = 0; channel < source.getNumChannels(); ++channel)
    {
        juce::LagrangeInterpolator interpolator;
        // No wrap-around: frames past the end of the source are read as silence.
        interpolator.process(ratio, source.getReadPointer(channel), resampled.getWritePointer(channel), length,
                             source.getNumSamples(), 0);
    }
    return resampled;
}

// Filled in field by field rather than with a braced initializer, so GCC adds no conditional cleanups for a
// partly built result, which only an exception could reach.
SampleLoadResult failure(const juce::String& error)
{
    SampleLoadResult result;
    result.error = error;
    return result;
}
} // namespace

SampleLoader::SampleLoader(StreamOpener open) : openStream(std::move(open))
{
}

SampleLoadResult SampleLoader::load(const juce::String& path, double targetSampleRate) const
{
    auto stream = openStream(path);
    if (stream == nullptr)
    {
        return failure("Cannot open " + path);
    }

    juce::AudioFormatManager formats;
    // GCOVR_EXCL_BR_START: GCC adds cleanup branches for the owning arguments that only an exception thrown by the
    // call can reach; gcov does not mark them as throw branches
    formats.registerFormat(new juce::WavAudioFormat(), true);
    formats.registerFormat(new juce::AiffAudioFormat(), false);
    formats.registerFormat(new juce::FlacAudioFormat(), false);
    const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(std::move(stream)));
    // GCOVR_EXCL_BR_STOP
    if (reader == nullptr)
    {
        return failure(path + " is not a supported audio file (WAV, AIFF or FLAC)");
    }

    const int channels = std::min(static_cast<int>(reader->numChannels), maxChannels);
    const auto length = static_cast<int>(reader->lengthInSamples);
    juce::AudioBuffer<float> audio(channels, length);
    reader->read(&audio, 0, length, 0, true, channels == maxChannels);

    if (!juce::approximatelyEqual(reader->sampleRate, targetSampleRate))
    {
        audio = resample(audio, reader->sampleRate, targetSampleRate);
    }
    SampleLoadResult result;
    result.audio = std::make_shared<const juce::AudioBuffer<float>>(std::move(audio));
    return result;
}
} // namespace beatrix
