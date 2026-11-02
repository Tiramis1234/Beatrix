#include <beatrix/engine/Engine.h>

namespace beatrix
{
void Engine::prepare(double /*sampleRate*/, int /*maximumBlockSize*/)
{
}

void Engine::setProject(const Project& /*snapshot*/)
{
}

void Engine::setInstrument(int /*channelIndex*/, std::unique_ptr<Instrument> /*instrument*/)
{
}

bool Engine::isPlaying() const
{
    return false;
}

int Engine::playheadStep() const
{
    return -1;
}

void Engine::render(juce::AudioBuffer<float>& buffer, int numSamples)
{
    buffer.clear(0, numSamples);
}
} // namespace beatrix
