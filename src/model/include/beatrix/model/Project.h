#pragma once

#include <beatrix/model/Channel.h>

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

    Project(); // 8 channels, all steps off, default tempo
    double tempo() const;
    void setTempo(double bpm); // clamps to [minTempo, maxTempo], rounds to 0.1 BPM
    int channelCount() const;
    Channel& channel(int index); // jassert on an invalid index
    const Channel& channel(int index) const;
    bool addChannel();             // false when there are already maxChannels
    bool removeChannel(int index); // false for the last channel or an invalid index
    bool operator==(const Project&) const = default;

private:
    bool isValidChannel(int index) const;

    double bpm = defaultTempo;
    std::vector<Channel> channels;
};
} // namespace beatrix
