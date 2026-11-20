#include <beatrix/engine/MixerTrackProcessor.h>
#include <beatrix/model/InstrumentParams.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <cmath>

namespace beatrix
{
namespace
{
constexpr double rampSeconds = 0.02;
} // namespace

MixerTrackProcessor::MixerTrackProcessor(bool appliesPan) : appliesPan(appliesPan)
{
}

void MixerTrackProcessor::prepare(double sampleRate)
{
    gain.reset(sampleRate, rampSeconds);
    reset();
}

void MixerTrackProcessor::reset()
{
    hasVolume = false;
}

void MixerTrackProcessor::process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                                  const MixerTrack& track)
{
    // GCOVR_EXCL_BR_START: the failing branches only log and break into a debugger, which no test does
    jassert(buffer.getNumChannels() >= 2);
    jassert(startSample >= 0 && numSamples >= 0 && startSample + numSamples <= buffer.getNumSamples());
    // GCOVR_EXCL_BR_STOP

    const float target = juce::Decibels::decibelsToGain(track.volumeDb, minGainDb);
    if (hasVolume)
    {
        gain.setTargetValue(target);
    }
    else
    {
        gain.setCurrentAndTargetValue(target);
        hasVolume = true;
    }

    float left = 1.0F;
    float right = 1.0F;
    if (appliesPan)
    {
        const float angle = (track.pan + 1.0F) * juce::MathConstants<float>::pi / 4.0F;
        left = std::cos(angle);
        right = std::sin(angle);
    }
    for (int i = startSample; i < startSample + numSamples; ++i)
    {
        const float factor = gain.getNextValue();
        buffer.setSample(0, i, buffer.getSample(0, i) * factor * left);
        buffer.setSample(1, i, buffer.getSample(1, i) * factor * right);
    }
}
} // namespace beatrix
