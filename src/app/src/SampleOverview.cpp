#include <beatrix/gui/SampleOverview.h>

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace beatrix
{
namespace
{
constexpr double hertzPerKilohertz = 1000.0;

// The loudest absolute level of any channel in [start, end) of the reader.
float peakOf(juce::AudioFormatReader& reader, std::int64_t start, std::int64_t end)
{
    if (end <= start)
    {
        return 0.0F;
    }

    std::vector<juce::Range<float>> levels(reader.numChannels);
    reader.readMaxLevels(start, end - start, levels.data(), static_cast<int>(reader.numChannels));
    float peak = 0.0F;
    for (const auto& level : levels)
    {
        peak = std::max({peak, std::abs(level.getStart()), std::abs(level.getEnd())});
    }
    return peak;
}

juce::String channelsText(int numChannels)
{
    if (numChannels == 1)
    {
        return "mono";
    }
    if (numChannels == 2)
    {
        return "stereo";
    }
    return juce::String(numChannels) + " channels";
}

// 44100 Hz is "44.1 kHz", 48000 Hz is "48 kHz".
juce::String rateText(double sampleRate)
{
    const double kilohertz = sampleRate / hertzPerKilohertz;
    const bool whole = kilohertz == std::floor(kilohertz);
    return juce::String(kilohertz, whole ? 0 : 1) + " kHz";
}
} // namespace

SampleOverview readSampleOverview(const StreamOpener& open, const juce::String& path, int barCount)
{
    if (path.isEmpty())
    {
        return {};
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto stream = open(path);
    if (stream == nullptr)
    {
        return {};
    }
    const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(std::move(stream)));
    if (reader == nullptr)
    {
        return {};
    }

    SampleOverview overview;
    overview.sampleRate = reader->sampleRate;
    overview.numChannels = static_cast<int>(reader->numChannels);
    overview.lengthSeconds = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
    const std::int64_t length = reader->lengthInSamples;
    for (int bar = 0; bar < barCount; ++bar)
    {
        overview.peaks.push_back(peakOf(*reader, bar * length / barCount, (bar + 1) * length / barCount));
    }
    return overview;
}

juce::String sampleInfoText(const SampleOverview& overview)
{
    if (!overview.isValid())
    {
        return {};
    }
    const juce::String separator(juce::CharPointer_UTF8(" \xc2\xb7 "));
    return rateText(overview.sampleRate) + separator + channelsText(overview.numChannels) + separator +
           juce::String(overview.lengthSeconds, 2) + " s";
}
} // namespace beatrix
