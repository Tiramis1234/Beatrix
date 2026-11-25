#pragma once

#include <beatrix/engine/SampleLoader.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace beatrix
{
// Shows the sample file of a sampler channel: its waveform as one bar per part of the file and a time axis, plus a
// line of text with its format and length. It reads the file itself, at the file's own sample rate, because the
// engine's copy (SampleManager) is resampled and stays on the audio side.
class SampleOverview final : public juce::Component
{
public:
    static constexpr int peakCount = 128;

    explicit SampleOverview(StreamOpener opener);

    // Reads the file; an empty path or a file that cannot be read leaves no sample.
    void setPath(const juce::String& path);

    [[nodiscard]] bool hasSample() const;
    // "44.1 kHz · mono · 0.42 s", or why there is no sample.
    [[nodiscard]] const juce::String& info() const;
    // The loudest sample of every channel in each of peakCount equal parts of the file; empty without a sample.
    [[nodiscard]] const std::vector<float>& peaks() const;
    [[nodiscard]] double lengthSeconds() const;

    void paint(juce::Graphics& g) override;

private:
    void clear(const juce::String& reason);

    StreamOpener open_;
    juce::String info_;
    std::vector<float> peaks_;
    double lengthSeconds_ = 0.0;

    JUCE_LEAK_DETECTOR(SampleOverview)
};
} // namespace beatrix
