#include <beatrix/model/Project.h>

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>

namespace beatrix
{
Project::Project() : channels(static_cast<size_t>(maxChannels))
{
}

double Project::tempo() const
{
    return bpm;
}

void Project::setTempo(double newBpm)
{
    bpm = std::round(std::clamp(newBpm, minTempo, maxTempo) * 10.0) / 10.0;
}

int Project::channelCount() const
{
    return static_cast<int>(channels.size());
}

Channel& Project::channel(int index)
{
    jassert(isValidChannel(index)); // GCOVR_EXCL_BR_LINE: the failing branch would index out of bounds
    return channels[static_cast<size_t>(index)];
}

const Channel& Project::channel(int index) const
{
    jassert(isValidChannel(index)); // GCOVR_EXCL_BR_LINE: the failing branch would index out of bounds
    return channels[static_cast<size_t>(index)];
}

bool Project::addChannel()
{
    if (channelCount() >= maxChannels)
    {
        return false;
    }

    channels.emplace_back();
    return true;
}

bool Project::removeChannel(int index)
{
    if (channelCount() <= 1 || !isValidChannel(index))
    {
        return false;
    }

    channels.erase(channels.begin() + index);
    return true;
}

bool Project::isValidChannel(int index) const
{
    return index >= 0 && index < channelCount();
}
} // namespace beatrix
