#include <beatrix/gui/EngineTransport.h>

namespace beatrix
{
EngineTransport::EngineTransport(Engine& engine) : engine_(&engine)
{
}

void EngineTransport::play()
{
    engine_->play();
}

void EngineTransport::stop()
{
    engine_->stop();
}

bool EngineTransport::isPlaying() const
{
    return engine_->isPlaying();
}

int EngineTransport::playheadStep() const
{
    return engine_->playheadStep();
}

void EngineTransport::previewChannel(int channelIndex)
{
    engine_->previewChannel(channelIndex);
}
} // namespace beatrix