#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <juce_audio_basics/juce_audio_basics.h>

namespace beatrix
{
// A monophonic oscillator with the waveform, pitch and gain of the channel's SynthParams. The amplitude is a plain
// gate: the tone sounds from noteOn to noteOff and starts from phase 0 on every noteOn. Saw and square are
// band-limited with polyBLEP; sine and triangle need no correction. The same signal goes to both output channels.
class SynthInstrument final : public Instrument
{
public:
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
    double phase = 0.0; // position in the current cycle, 0 to 1
    bool gateOpen = false;
};
} // namespace beatrix
