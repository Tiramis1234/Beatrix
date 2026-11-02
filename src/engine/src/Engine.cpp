#include <beatrix/engine/Engine.h>

#include <atomic>

namespace beatrix
{
// What the message thread shares with the audio thread must never block it.
static_assert(std::atomic<bool>::is_always_lock_free);

void Engine::prepare(double /*sampleRate*/, int /*maximumBlockSize*/)
{
}

void Engine::setProject(const Project& /*snapshot*/)
{
}

void Engine::setInstrument(int /*channelIndex*/, std::unique_ptr<Instrument> /*instrument*/)
{
}

void Engine::play()
{
    playing = true;
}

void Engine::stop()
{
    playing = false;
}

bool Engine::isPlaying() const
{
    return playing;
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
