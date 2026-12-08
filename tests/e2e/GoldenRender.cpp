#include "GoldenRender.h"

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/engine/WavExporter.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectFile.h>

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace beatrix::e2e
{
LoadedProject loadProjectFile(const juce::File& file)
{
    if (!file.existsAsFile())
    {
        return {std::nullopt, "Cannot read " + file.getFullPathName()};
    }
    auto result =
        loadProjectJson(file.loadFileAsString(), file, [](const juce::File& sample) { return sample.existsAsFile(); });
    if (!result.project.has_value())
    {
        return {std::nullopt, file.getFullPathName() + ": " + result.error};
    }
    if (!result.warnings.isEmpty())
    {
        return {std::nullopt, file.getFullPathName() + ": " + result.warnings.joinIntoString("; ")};
    }
    return {std::move(result.project), {}};
}

RenderedWav renderProject(const beatrix::Project& project)
{
    const SampleLoader loader([](const juce::String& path) { return juce::File(path).createInputStream(); });
    auto channels = project;
    std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> samples;
    for (int channel = 0; channel < channels.channelCount(); ++channel)
    {
        const auto& params = channels.channel(channel).sampler();
        if (channels.channel(channel).instrument() != InstrumentType::sampler || params.samplePath.isEmpty())
        {
            samples.emplace_back();
            continue;
        }
        auto loaded = loader.load(params.samplePath, renderSampleRate);
        if (loaded.audio == nullptr)
        {
            return {{}, params.samplePath + ": " + loaded.error};
        }
        samples.push_back(std::move(loaded.audio));
    }

    RenderedWav rendered;
    {
        juce::MemoryOutputStream out(rendered.wav, false);
        WavExporter exporter(project, std::move(samples), WavExportSettings{renderSampleRate, renderLoops});
        if (!exporter.run(out, [](float) { return true; }))
        {
            rendered.error = "The export failed";
        }
    }
    return rendered;
}

DecodedWav decodeWav(const juce::MemoryBlock& wav)
{
    juce::WavAudioFormat format;
    const std::unique_ptr<juce::AudioFormatReader> reader(
        format.createReaderFor(new juce::MemoryInputStream(wav, false), true));
    if (reader == nullptr)
    {
        return {{}, 0.0, "Not a WAV file"};
    }
    DecodedWav decoded;
    decoded.sampleRate = reader->sampleRate;
    decoded.audio.setSize(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
    reader->read(&decoded.audio, 0, decoded.audio.getNumSamples(), 0, true, true);
    return decoded;
}

float maxDifference(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    const int samples = std::max(a.getNumSamples(), b.getNumSamples());
    float largest = 0.0F;
    for (int channel = 0; channel < a.getNumChannels(); ++channel)
    {
        for (int sample = 0; sample < samples; ++sample)
        {
            const float left = sample < a.getNumSamples() ? a.getSample(channel, sample) : 0.0F;
            const float right = sample < b.getNumSamples() ? b.getSample(channel, sample) : 0.0F;
            largest = std::max(largest, std::abs(left - right));
        }
    }
    return largest;
}
} // namespace beatrix::e2e
