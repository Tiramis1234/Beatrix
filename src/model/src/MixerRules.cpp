#include <beatrix/model/MixerRules.h>

namespace beatrix
{
namespace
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
} // namespace

bool isAudible(const Project& project, int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= project.channelCount())
    {
        return false;
    }

    const MixerTrack& track = project.channel(channelIndex).mixer();
    if (track.mute)
    {
        return false;
    }
    return track.solo || !anyChannelSoloed(project);
}
} // namespace beatrix
