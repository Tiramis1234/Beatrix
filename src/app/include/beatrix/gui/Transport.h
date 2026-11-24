#pragma once

namespace beatrix
{
// What the transport bar and the instrument editor control. #60 implements it over the engine (EngineTransport).
class Transport
{
public:
    Transport() = default;
    Transport(const Transport&) = default;
    Transport(Transport&&) = default;
    Transport& operator=(const Transport&) = default;
    Transport& operator=(Transport&&) = default;
    virtual ~Transport() = default;
    virtual void play() = 0;
    virtual void stop() = 0;
    [[nodiscard]] virtual bool isPlaying() const = 0;
    [[nodiscard]] virtual int playheadStep() const = 0; // −1 when stopped
    virtual void previewChannel(int channelIndex) = 0;  // plays the channel once, outside the pattern
};
} // namespace beatrix
