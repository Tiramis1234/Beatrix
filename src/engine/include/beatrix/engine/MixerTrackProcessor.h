#pragma once

#include <beatrix/model/MixerTrack.h>

#include <juce_audio_basics/juce_audio_basics.h>

namespace beatrix
{
// Applies the volume and the constant-power pan of one mixer track to a stereo buffer. It runs on the audio thread, so
// it does not lock, allocate or do I/O. The gain follows the volume in a 20 ms ramp, so a change makes no click; the
// first block after prepare() starts at the volume at once. The pan follows the same ramp, so a pan change makes no
// click either and the power stays constant along the way.
class MixerTrackProcessor
{
public:
    // Without pan both channels keep their level, as the master needs; with it a centred track is about 3 dB quieter.
    explicit MixerTrackProcessor(bool appliesPan = true);
    // Sets the length of the ramp for the sample rate and forgets the previous volume.
    void prepare(double sampleRate);
    // Forgets the previous volume and keeps the ramp length, so the next process() starts at its volume at once.
    void reset();
    // In place on a stereo buffer. Changes the samples [startSample, startSample + numSamples) of channels 0 and 1:
    // `track.volumeDb` of minGainDb is silence; `track.pan` scales the left channel by cos θ and the right by sin θ,
    // θ = (pan + 1) · π/4.
    void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, const MixerTrack& track);

private:
    bool panEnabled;
    juce::SmoothedValue<float> gain;
    juce::SmoothedValue<float> pan; // follows track.pan in the same ramp as the gain
    bool hasVolume = false;         // false until the first process() after prepare() or reset()
};
} // namespace beatrix
