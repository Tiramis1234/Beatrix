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

MixerTrackProcessor::MixerTrackProcessor(bool appliesPan) : panEnabled(appliesPan)
{
}

void MixerTrackProcessor::prepare(double sampleRate, int maximumBlockSize)
{
    chain.prepare(sampleRate, maximumBlockSize);
    gain.reset(sampleRate, rampSeconds);
    pan.reset(sampleRate, rampSeconds);
    reset();
}

EffectChain& MixerTrackProcessor::effects()
{
    return chain;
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

    chain.process(buffer, startSample, numSamples);

    const float target = juce::Decibels::decibelsToGain(track.volumeDb, minGainDb);
    if (hasVolume)
    {
        gain.setTargetValue(target);
        pan.setTargetValue(track.pan);
    }
    else
    {
        gain.setCurrentAndTargetValue(target);
        pan.setCurrentAndTargetValue(track.pan);
        hasVolume = true;
    }

    for (int i = startSample; i < startSample + numSamples; ++i)
    {
        const float factor = gain.getNextValue();
        const float angle = (pan.getNextValue() + 1.0F) * juce::MathConstants<float>::pi / 4.0F;
        const float left = panEnabled ? std::cos(angle) : 1.0F;
        const float right = panEnabled ? std::sin(angle) : 1.0F;
        buffer.setSample(0, i, buffer.getSample(0, i) * factor * left);
        buffer.setSample(1, i, buffer.getSample(1, i) * factor * right);
    }
}
} // namespace beatrix
