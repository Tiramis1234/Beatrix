#include <beatrix/model/MixerRules.h>

namespace beatrix
{
bool anyChannelSoloed(const Project& project)
{
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        if (project.channel(channel).mixer().solo)
        {
            return true;
        }
    }
    return false;
}

bool isAudible(const MixerTrack& track, bool anySoloed)
{
    if (track.mute)
    {
        return false;
    }
    return track.solo || !anySoloed;
}

bool isAudible(const Project& project, int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= project.channelCount())
    {
        return false;
    }
    return isAudible(project.channel(channelIndex).mixer(), anyChannelSoloed(project));
}
} // namespace beatrix
