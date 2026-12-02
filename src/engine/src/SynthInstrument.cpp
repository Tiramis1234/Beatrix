#include <beatrix/engine/SynthInstrument.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <numbers>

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
} // namespace

void SynthInstrument::prepare(double newSampleRate, int /*maximumBlockSize*/)
{
    sampleRate = newSampleRate;
}

void SynthInstrument::update(const Channel& channel)
{
    const SynthParams& params = channel.synth();
    waveform = params.waveform;
    note = params.note;
    gain = juce::Decibels::decibelsToGain(params.gainDb, minGainDb);
}

void SynthInstrument::noteOn()
{
    gateOpen = true;
    phase = 0.0;
}

void SynthInstrument::noteOff()
{
    gateOpen = false;
}

void SynthInstrument::reset()
{
    gateOpen = false;
}

void SynthInstrument::render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (!gateOpen)
    {
        return;
    }

    const double increment = noteFrequency(note) / sampleRate;
    for (int i = startSample; i < startSample + numSamples; ++i)
    {
        const auto value = static_cast<float>(waveValue(waveform, phase, increment)) * gain;
        buffer.addSample(0, i, value);
        buffer.addSample(1, i, value);
        phase += increment;
        if (phase >= 1.0)
        {
            phase -= 1.0;
        }
    }
}
} // namespace beatrix
