#pragma once

#include <beatrix/engine/EffectChain.h>
#include <beatrix/model/MixerTrack.h>

#include <juce_audio_basics/juce_audio_basics.h>

namespace beatrix
{
// Runs the effect chain of one mixer track and then applies its volume and constant-power pan to a stereo buffer. It
// runs on the audio thread, so it does not lock, allocate or do I/O. The gain follows the volume in a 20 ms ramp, so a
// change makes no click; the first block after prepare() starts at the volume at once. The pan follows the same ramp,
// so a pan change makes no click either and the power stays constant along the way.
class MixerTrackProcessor
{
public:
    // Without pan both channels keep their level, as the master needs; with it a centred track is about 3 dB quieter.
    explicit MixerTrackProcessor(bool appliesPan = true);
    // Sets the length of the ramp for the sample rate, forgets the previous volume and prepares the effect chain.
    void prepare(double sampleRate, int maximumBlockSize);
    // Forgets the previous volume and keeps the ramp length, so the next process() starts at its volume at once.
    void reset();
    // In place on a stereo buffer. Changes the samples [startSample, startSample + numSamples) of channels 0 and 1:
    // first the effect chain, then the volume and the pan. `track.volumeDb` of minGainDb is silence; `track.pan` scales
    // the left channel by cos θ and the right by sin θ, θ = (pan + 1) · π/4.
    void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, const MixerTrack& track);
    // The track's effects, empty until something adds one; add effects only before prepare(), see EffectChain.
    [[nodiscard]] EffectChain& effects();

private:
    bool panEnabled;
    juce::SmoothedValue<float> gain;
    juce::SmoothedValue<float> pan; // follows track.pan in the same ramp as the gain
    bool hasVolume = false;         // false until the first process() after prepare() or reset()
    EffectChain chain;
};
} // namespace beatrix
