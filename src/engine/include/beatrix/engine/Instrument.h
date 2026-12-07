#pragma once

#include <beatrix/model/Channel.h>

#include <juce_audio_basics/juce_audio_basics.h>

namespace beatrix
{
// The sound source of one channel. update, noteOn, noteOff, render and reset run on the audio thread, so none of them
// may lock, allocate or do I/O. prepare runs on the thread that calls Engine::prepare or Engine::setInstrument.
// After stop() the engine sends noteOff to the notes that are still open, then calls reset on every instrument, and
// then calls nothing until the next play() or a preview of its channel (Engine::previewChannel).
class Instrument
{
public:
    Instrument() = default;
    Instrument(const Instrument&) = default;
    Instrument(Instrument&&) = default;
    Instrument& operator=(const Instrument&) = default;
    Instrument& operator=(Instrument&&) = default;
    virtual ~Instrument() = default;
    virtual void prepare(double sampleRate, int maximumBlockSize) = 0;
    virtual void update(const Channel& channel) = 0; // start of every block, with the current snapshot
    virtual void noteOn() = 0;                       // the note starts at the next rendered sample
    virtual void noteOff() = 0;
    // Silences the instrument: drops any voice, tail or envelope state, whether or not a note is open.
    virtual void reset() = 0;
    // Adds (does not replace) stereo output into buffer[startSample, startSample + numSamples).
    virtual void render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) = 0;
};
} // namespace beatrix
