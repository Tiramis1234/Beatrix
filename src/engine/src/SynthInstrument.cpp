#include <beatrix/engine/SynthInstrument.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <tuple>

namespace beatrix
{
namespace
{
// Equal temperament with A4 = MIDI 69 = 440 Hz.
double noteFrequency(int note)
{
    return 440.0 * std::pow(2.0, static_cast<double>(note - 69) / 12.0);
}

// The polyBLEP correction for a jump of -2 at phase 0 (a saw's wrap), spread over the sample before and the
// sample after it. increment is the phase advance per sample.
double polyBlep(double phase, double increment)
{
    if (phase < increment)
    {
        const double x = phase / increment;
        return x + x - (x * x) - 1.0;
    }
    if (phase > 1.0 - increment)
    {
        const double x = (phase - 1.0) / increment;
        return (x * x) + x + x + 1.0;
    }
    return 0.0;
}

double waveValue(Waveform waveform, double phase, double increment)
{
    switch (waveform)
    {
    case Waveform::sine:
        return std::sin(2.0 * std::numbers::pi * phase);
    case Waveform::square:
    {
        const double plain = phase < 0.5 ? 1.0 : -1.0;
        return plain + polyBlep(phase, increment) - polyBlep(std::fmod(phase + 0.5, 1.0), increment);
    }
    case Waveform::triangle:
        return 1.0 - (4.0 * std::abs(std::fmod(phase + 0.25, 1.0) - 0.5));
    case Waveform::saw:
    default:
        return (2.0 * phase) - 1.0 - polyBlep(phase, increment);
    }
}
constexpr double declickSeconds = 0.005;

int declickLength(double sampleRate)
{
    return juce::roundToInt(declickSeconds * sampleRate);
}

void advance(double& phase, double increment)
{
    phase += increment;
    if (phase >= 1.0)
    {
        phase -= 1.0;
    }
}

juce::ADSR::Parameters envelopeParameters(const SynthParams& params)
{
    return {params.attackMs / 1000.0F, params.decayMs / 1000.0F, params.sustain, params.releaseMs / 1000.0F};
}

// The highest cutoff the model allows; there the filter is open.
constexpr float openCutoffHz = 20000.0F;
// The filter can only represent cutoffs below half the sample rate.
constexpr double highestCutoffRatio = 0.49;
constexpr double minResonanceQ = std::numbers::sqrt2 / 2.0;
constexpr double maxResonanceQ = 10.0;

// Q grows exponentially with the resonance, from 1 / sqrt 2 (no boost at the cutoff) to 10.
double resonanceQ(float resonance)
{
    return minResonanceQ * std::pow(maxResonanceQ / minResonanceQ, static_cast<double>(resonance));
}

void prepareFilter(juce::dsp::StateVariableTPTFilter<double>& filter, double sampleRate, int maximumBlockSize)
{
    filter.prepare(
        {.sampleRate = sampleRate, .maximumBlockSize = static_cast<juce::uint32>(maximumBlockSize), .numChannels = 1});
}

void setFilter(juce::dsp::StateVariableTPTFilter<double>& filter, const SynthParams& params, double sampleRate)
{
    filter.setCutoffFrequency(std::min(static_cast<double>(params.cutoffHz), highestCutoffRatio * sampleRate));
    filter.setResonance(resonanceQ(params.resonance));
}

bool sameEnvelope(const SynthParams& a, const SynthParams& b)
{
    return std::tie(a.attackMs, a.decayMs, a.sustain, a.releaseMs) ==
           std::tie(b.attackMs, b.decayMs, b.sustain, b.releaseMs);
}
} // namespace

SynthInstrument::SynthInstrument() : declickSamples(declickLength(sampleRate))
{
    envelope.setParameters(envelopeParameters(envelopeParams));
    for (auto& each : filters)
    {
        prepareFilter(each, sampleRate, 0);
        setFilter(each, envelopeParams, sampleRate);
    }
}

void SynthInstrument::prepare(double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate;
    envelope.setSampleRate(newSampleRate);
    declickSamples = declickLength(newSampleRate);
    for (auto& each : filters)
    {
        prepareFilter(each, newSampleRate, maximumBlockSize);
    }
}

void SynthInstrument::update(const Channel& channel)
{
    const SynthParams& params = channel.synth();
    waveform = params.waveform;
    note = params.note;
    gain = juce::Decibels::decibelsToGain(params.gainDb, minGainDb);
    filterOpen = params.cutoffHz >= openCutoffHz;
    for (auto& each : filters)
    {
        setFilter(each, params, sampleRate);
    }
    // Only on a change: juce::ADSR recomputes a running release from the sustain level, which with sustain 0 would cut
    // a release that started during the attack or decay.
    if (!sameEnvelope(params, envelopeParams))
    {
        envelopeParams = params;
        envelope.setParameters(envelopeParameters(params));
    }
}

void SynthInstrument::noteOn()
{
    // A note that has not rendered a sample yet is silent: a second noteOn on the same sample keeps the fade of the
    // note that sounds.
    if (envelope.isActive() && level > 0.0F)
    {
        fadePhase = phase;
        fadeLevel = level;
        fadeLeft = declickSamples;
        noteFilterIndex = 1 - noteFilterIndex; // the cut note keeps its filter
    }
    noteFilter().reset();
    envelope.reset();
    envelope.noteOn();
    level = 0.0F;
    phase = 0.0;
}

void SynthInstrument::noteOff()
{
    envelope.noteOff();
}

void SynthInstrument::reset()
{
    envelope.reset();
    fadeLeft = 0;
}

void SynthInstrument::render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (!envelope.isActive() && fadeLeft == 0)
    {
        return;
    }

    const double increment = noteFrequency(note) / sampleRate;
    for (int i = startSample; i < startSample + numSamples; ++i)
    {
        level = envelope.getNextSample();
        double value = waveValue(waveform, phase, increment);
        if (!filterOpen)
        {
            value = noteFilter().processSample(0, value);
        }
        value *= level;
        advance(phase, increment);
        if (fadeLeft > 0)
        {
            --fadeLeft;
            const double fade = static_cast<double>(fadeLevel) * fadeLeft / declickSamples;
            double faded = waveValue(waveform, fadePhase, increment);
            if (!filterOpen)
            {
                faded = fadeFilter().processSample(0, faded);
            }
            value += faded * fade;
            advance(fadePhase, increment);
        }
        const auto sample = static_cast<float>(value) * gain;
        buffer.addSample(0, i, sample);
        buffer.addSample(1, i, sample);
    }
}

juce::dsp::StateVariableTPTFilter<double>& SynthInstrument::noteFilter()
{
    return filters.at(noteFilterIndex);
}

juce::dsp::StateVariableTPTFilter<double>& SynthInstrument::fadeFilter()
{
    return filters.at(1 - noteFilterIndex);
}
} // namespace beatrix
