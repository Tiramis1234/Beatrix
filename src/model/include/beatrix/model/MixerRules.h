#pragma once

#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Project.h>

namespace beatrix
{
// True when the channel is heard. Solo is additive: while any channel is soloed, only soloed channels are heard. Mute
// wins over solo on the same channel, and a muted soloed channel still silences the channels that are not soloed. The
// master's mute and solo are ignored (ADR-0021). An invalid channel index is not audible.
bool isAudible(const Project& project, int channelIndex);

// The same rule for one channel's track when the caller already knows whether any channel is soloed, so checking
// every channel scans for solo only once.
bool isAudible(const MixerTrack& track, bool anySoloed);

// True when at least one channel (not the master) is soloed.
bool anyChannelSoloed(const Project& project);
} // namespace beatrix
