#pragma once

#include <beatrix/model/Channel.h>
#include <beatrix/model/MixerTrack.h>

#include <juce_core/juce_core.h>

#include <array>
#include <vector>

namespace beatrix
{
class Project
{
public:
    static constexpr double minTempo = 40.0;
    static constexpr double maxTempo = 300.0;
    static constexpr double defaultTempo = 120.0;
    static constexpr int maxChannels = 8;
    static constexpr int defaultStepCount = 16;
    static constexpr std::array<int, 4> allowedStepCounts{16, 24, 32, 64};

    Project(); // 8 channels named "Channel 1" to "Channel 8", all steps off, default tempo
    [[nodiscard]] double tempo() const;
    void setTempo(double bpm); // clamps to [minTempo, maxTempo], rounds to 0.1 BPM
    [[nodiscard]] int channelCount() const;
    Channel& channel(int index); // jassert on an invalid index
    [[nodiscard]] const Channel& channel(int index) const;
    // The length of every pattern in steps. Steps beyond it stay in the patterns, but are not played or shown.
    [[nodiscard]] int stepCount() const;
    bool setStepCount(int count);  // false, and no change, for a value not in allowedStepCounts
    bool addChannel();             // false when there are already maxChannels
    bool removeChannel(int index); // false for the last channel or an invalid index
    [[nodiscard]] const MixerTrack& master() const;
    void setMaster(const MixerTrack& track); // stores clamped(track)
    bool operator==(const Project&) const = default;

private:
    [[nodiscard]] bool isValidChannel(int index) const;
    [[nodiscard]] juce::String nextChannelName() const; // "Channel N" with the lowest free N

    double bpm = defaultTempo;
    int steps = defaultStepCount;
    std::vector<Channel> channels;
    MixerTrack masterTrack;
};
} // namespace beatrix
