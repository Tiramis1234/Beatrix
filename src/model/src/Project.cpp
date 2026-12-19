#include <beatrix/model/Project.h>

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>

namespace beatrix
{
Project::Project()
{
    for (int count = 0; count < maxChannels; ++count)
    {
        addChannel();
    }
}

double Project::tempo() const
{
    return bpm;
}

void Project::setTempo(double newBpm)
{
    bpm = std::round(std::clamp(newBpm, minTempo, maxTempo) * 10.0) / 10.0;
}

int Project::stepCount() const
{
    return steps;
}

bool Project::setStepCount(int newSteps)
{
    if (std::ranges::find(allowedStepCounts, newSteps) == allowedStepCounts.end())
    {
        return false;
    }
    steps = newSteps;
    return true;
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

    const juce::String nextName = nextChannelName();
    Channel& added = channels.emplace_back();
    added.setName(nextName);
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

const MixerTrack& Project::master() const
{
    return masterTrack;
}

void Project::setMaster(const MixerTrack& track)
{
    masterTrack = clamped(track);
}

bool Project::isValidChannel(int index) const
{
    return index >= 0 && index < channelCount();
}

juce::String Project::nextChannelName() const
{
    // Ends because there are fewer channels than numbers to try.
    for (int number = 1;; ++number)
    {
        const juce::String candidate = "Channel " + juce::String(number);
        const bool isTaken =
            std::ranges::any_of(channels, [&candidate](const Channel& channel) { return channel.name() == candidate; });

        if (!isTaken)
        {
            return candidate;
        }
    }
}
} // namespace beatrix
