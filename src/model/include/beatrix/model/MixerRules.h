#pragma once

#include <beatrix/model/Project.h>

namespace beatrix
{
// True when the channel is heard. Solo is additive: while any channel is soloed, only soloed channels are heard. Mute
// wins over solo on the same channel, and a muted soloed channel still silences the channels that are not soloed. The
// master's mute and solo are ignored (ADR-0021). An invalid channel index is not audible.
bool isAudible(const Project& project, int channelIndex);
} // namespace beatrix
