#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <memory>

namespace beatrix
{
// Plays one sample from start to end on every noteOn. There is one voice: a new noteOn cuts the previous one, and
// noteOff is ignored; only reset() cuts the voice before its end. A mono sample plays on both output channels. The
// pitch plays the sample 2^(semitones / 12) times as fast, with linear interpolation between its frames.
class SamplerInstrument final : public Instrument
{
public:
    // The buffer is already at the engine sample rate (see #32). Call it before playback; it cuts a playing voice.
    // A buffer without channels counts as no sample.
    void setSample(std::shared_ptr<const juce::AudioBuffer<float>> newSample);
    void prepare(double sampleRate, int maximumBlockSize) override;
    void update(const Channel& channel) override;
    void noteOn() override;
    void noteOff() override;
    void reset() override;
    void render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    std::shared_ptr<const juce::AudioBuffer<float>> sample;
    float gain = 1.0F;
    double rate = 1.0;     // sample frames per output frame
    double position = 0.0; // in sample frames, between two frames when pitched
    bool voiceActive = false;
};
} // namespace beatrix
