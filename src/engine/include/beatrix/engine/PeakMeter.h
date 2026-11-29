#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>

namespace beatrix
{
struct StereoPeak
{
    float left = 0.0F;
    float right = 0.0F;
};

// Measures the peaks of stereo audio for the GUI. measure() runs on the audio thread and does not lock, allocate or do
// I/O; take(), clipped() and resetClip() run on the message thread. The peaks are linear (1.0 is 0 dBFS).
class PeakMeter
{
public:
    // The largest absolute sample of each channel in [startSample, startSample + numSamples), kept until the next
    // take() if it is larger than what is already kept. A sample above 1.0 also latches the clip flag.
    void measure(const juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    // The peaks since the last call, which starts the next measurement from silence.
    [[nodiscard]] StereoPeak take() const;
    // True once a sample went above 0 dBFS, until resetClip(); take() does not clear it.
    [[nodiscard]] bool clipped() const;
    void resetClip();

private:
    // The reader resets the peaks, so they are mutable like the clip flag the GUI clears.
    mutable std::atomic<float> left{0.0F};
    mutable std::atomic<float> right{0.0F};
    std::atomic<bool> clip{false};
};
} // namespace beatrix
