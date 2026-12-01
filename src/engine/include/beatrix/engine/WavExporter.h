#pragma once

#include <beatrix/model/Project.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <functional>
#include <memory>
#include <vector>

namespace beatrix
{
struct WavExportSettings
{
    double sampleRate = 44100.0;
    int loops = 4;
};

class WavExporter
{
public:
    // samples[i] is the loaded sample of channel i (null for none or synth channels).
    WavExporter(Project project, std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> samples,
                WavExportSettings settings);
    // onProgress gets 0..1 and returns false to cancel. Returns false if cancelled or on a write error.
    bool run(juce::OutputStream& out, const std::function<bool(float progress)>& onProgress);

private:
    Project project;
    std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> samples;
    WavExportSettings settings;
};
} // namespace beatrix
