#pragma once

#include <beatrix/engine/SampleLoader.h>

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>

#include <vector>

namespace beatrix
{
// What the sampler editor shows of a sample file: its format and the outline of its waveform.
struct SampleOverview
{
    double sampleRate = 0.0;
    int numChannels = 0;
    double lengthSeconds = 0.0;
    std::vector<float> peaks; // one per bar, the loudest absolute level of any channel in it

    // Out of line, so the GUI library's copy is the one the tests run (an inline copy may come from the tests).
    [[nodiscard]] bool isValid() const;
};

// Reads the header and the peaks of the WAV, AIFF or FLAC file at the path, split into barCount bars of equal length.
// Runs on the calling thread. An empty path opens nothing; a file that cannot be read gives an invalid overview.
SampleOverview readSampleOverview(const StreamOpener& open, const juce::String& path, int barCount);

// "44.1 kHz · mono · 0.42 s"; empty for an invalid overview.
juce::String sampleInfoText(const SampleOverview& overview);

// The bars that draw the peaks in the area: the width is shared equally, each bar is gap narrower than its share,
// centred on the middle line and as tall as its peak times the area's height (a peak above 1 fills the height).
std::vector<juce::Rectangle<float>> peakBars(const std::vector<float>& peaks, juce::Rectangle<float> area, float gap);
} // namespace beatrix
