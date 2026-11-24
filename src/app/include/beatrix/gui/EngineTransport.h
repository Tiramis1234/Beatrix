#pragma once

#include <beatrix/engine/Engine.h>
#include <beatrix/gui/Transport.h>

namespace beatrix
{
// The GUI's view of the engine: Play and Stop start and stop it, the playhead is the step it plays, and a preview plays
// one channel through it.
class EngineTransport final : public Transport
{
public:
    explicit EngineTransport(Engine& engine);

    void play() override;
    void stop() override;
    [[nodiscard]] bool isPlaying() const override;
    [[nodiscard]] int playheadStep() const override;
    void previewChannel(int channelIndex) override;

private:
    Engine* engine_;
};
} // namespace beatrix