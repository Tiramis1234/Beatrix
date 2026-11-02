#pragma once

namespace beatrix
{
struct MixerTrack
{
    float volumeDb = 0.0F; // [minGainDb, maxGainDb]; minGainDb means silence
    float pan = 0.0F;      // −1 hard left … +1 hard right
    bool mute = false;
    bool solo = false;
    bool operator==(const MixerTrack&) const = default;
};

MixerTrack clamped(MixerTrack track);
} // namespace beatrix
