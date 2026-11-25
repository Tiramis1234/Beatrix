#pragma once

#include <beatrix/engine/Engine.h>
#include <beatrix/gui/Transport.h>

namespace beatrix
{
// The transport bar's view of the engine: Play and Stop start and stop it, and the playhead is the step it plays.
// Preview plays one channel through the engine (Engine::previewChannel).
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