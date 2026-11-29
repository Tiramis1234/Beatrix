#include <beatrix/engine/PeakMeter.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>

namespace beatrix
{
// What the audio thread shares with the message thread must never block it.
static_assert(std::atomic<float>::is_always_lock_free && std::atomic<bool>::is_always_lock_free);

namespace
{
// Keeps the larger of the stored and the new value. The reader may reset the value in between, which the retry
// handles, so a peak that was already read is never stored again.
void raise(std::atomic<float>& stored, float value)
{
    float current = stored.load();
    // GCOVR_EXCL_BR_START: the retry runs only when the reader resets the peak between the load and the exchange,
    // which a test cannot time
    while (value > current && !stored.compare_exchange_weak(current, value))
    {
    }
    // GCOVR_EXCL_BR_STOP
}
} // namespace

void PeakMeter::measure(const juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    // GCOVR_EXCL_BR_START: the failing branches only log and break into a debugger, which no test does
    jassert(buffer.getNumChannels() >= 2);
    jassert(startSample >= 0 && numSamples >= 0 && startSample + numSamples <= buffer.getNumSamples());
    // GCOVR_EXCL_BR_STOP

    const float leftPeak = buffer.getMagnitude(0, startSample, numSamples);
    const float rightPeak = buffer.getMagnitude(1, startSample, numSamples);
    raise(left, leftPeak);
    raise(right, rightPeak);
    if (leftPeak > 1.0F || rightPeak > 1.0F)
    {
        clip = true;
    }
}

StereoPeak PeakMeter::take() const
{
    return {.left = left.exchange(0.0F), .right = right.exchange(0.0F)};
}

bool PeakMeter::clipped() const
{
    return clip;
}

void PeakMeter::resetClip()
{
    clip = false;
}
} // namespace beatrix
