#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

namespace beatrix
{
// A monophonic oscillator with the waveform, pitch and gain of the channel's SynthParams, through their low-pass
// state-variable filter (cutoff and resonance) and shaped by their linear ADSR amplitude envelope: noteOn starts the
// attack from phase 0 with the filter at rest, noteOff starts the release, and the tone sounds until the release ends.
// A noteOn while a note still sounds fades that note out over 5 ms next to the new one, with its own filter, so the
// retrigger does not click. The highest cutoff, 20 kHz, leaves the tone unfiltered. Saw and square are band-limited
// with polyBLEP; sine and triangle need no correction. The same signal goes to both output channels.
class SynthInstrument final : public Instrument
{
public:
    SynthInstrument();
    void prepare(double sampleRate, int maximumBlockSize) override;
    void update(const Channel& channel) override;
    void noteOn() override;
    void noteOff() override;
    void reset() override;
    void render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    double sampleRate = 44100.0;
    Waveform waveform = SynthParams{}.waveform;
    int note = SynthParams{}.note;
    float gain = 1.0F;
    double phase = 0.0;         // position in the current cycle, 0 to 1
    SynthParams envelopeParams; // only the envelope fields are used: what the envelope was last set to
    juce::ADSR envelope;
    bool filterOpen = false;                          // the cutoff is at its highest: the tone is not filtered
    juce::dsp::StateVariableTPTFilter<double> filter; // of the note that sounds; every note starts it from silence
    float level = 0.0F;                               // the envelope at the last rendered sample
    // The note a retrigger cut: it fades out linearly from fadeLevel over declickSamples.
    int declickSamples;
    int fadeLeft = 0; // samples until it is silent
    double fadePhase = 0.0;
    float fadeLevel = 0.0F;
    juce::dsp::StateVariableTPTFilter<double> fadeFilter; // the filter the cut note had, so it fades out smoothly
};
} // namespace beatrix
