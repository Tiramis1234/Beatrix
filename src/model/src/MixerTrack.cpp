#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerTrack.h>

#include <algorithm>

namespace beatrix
{
MixerTrack clamped(MixerTrack track)
{
    track.volumeDb = std::clamp(track.volumeDb, minGainDb, maxGainDb);
    track.pan = std::clamp(track.pan, -1.0F, 1.0F);
    return track;
}
} // namespace beatrix
