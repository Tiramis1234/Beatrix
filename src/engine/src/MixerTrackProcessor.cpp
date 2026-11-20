#include <beatrix/engine/MixerTrackProcessor.h>
#include <beatrix/model/InstrumentParams.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace beatrix
{
namespace
{
constexpr double rampSeconds = 0.02;
} // namespace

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

    for (int i = startSample; i < startSample + numSamples; ++i)
    {
        const float factor = gain.getNextValue();
        buffer.setSample(0, i, buffer.getSample(0, i) * factor);
        buffer.setSample(1, i, buffer.getSample(1, i) * factor);
    }
}
} // namespace beatrix
