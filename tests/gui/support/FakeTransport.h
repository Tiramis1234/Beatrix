#pragma once

#include <beatrix/gui/Transport.h>

#include <vector>

namespace beatrix::test
{
// Records play, stop and preview calls; the test sets the playhead step the transport reports.
class FakeTransport final : public Transport
{
public:
    void play() override
    {
        playing = true;
        ++playCalls;
    }

    void stop() override
    {
        playing = false;
        step = -1;
        ++stopCalls;
    }

    [[nodiscard]] bool isPlaying() const override
    {
        return playing;
    }

    [[nodiscard]] int playheadStep() const override
    {
        return step;
    }

    void previewChannel(int channelIndex) override
    {
        previewedChannels.push_back(channelIndex);
    }

    bool playing = false;
    int step = -1;
    int playCalls = 0;
    int stopCalls = 0;
    std::vector<int> previewedChannels;
};
} // namespace beatrix::test
