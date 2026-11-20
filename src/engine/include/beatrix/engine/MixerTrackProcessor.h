#pragma once

#include <beatrix/model/MixerTrack.h>

#include <juce_audio_basics/juce_audio_basics.h>

namespace beatrix
{
// Applies the volume of one mixer track to a stereo buffer. It runs on the audio thread, so it does not lock,
// allocate or do I/O. The gain follows the volume in a 20 ms ramp, so a change makes no click; the first block after
// prepare() starts at the volume at once.
class MixerTrackProcessor
{
public:
    // Sets the length of the ramp for the sample rate and forgets the previous volume.
    void prepare(double sampleRate);
    // Forgets the previous volume and keeps the ramp length, so the next process() starts at its volume at once.
    void reset();
    // In place on a stereo buffer; #38 adds pan to the same call. Changes the samples
    // [startSample, startSample + numSamples) of channels 0 and 1: `track.volumeDb` of minGainDb is silence.
    void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, const MixerTrack& track);

private:
    juce::SmoothedValue<float> gain;
    bool hasVolume = false; // false until the first process() after prepare()
};
} // namespace beatrix
