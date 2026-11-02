#include <beatrix/engine/Engine.h>

#include <atomic>
#include <cstddef>
#include <utility>

namespace beatrix
{
// What the message thread shares with the audio thread must never block it.
static_assert(std::atomic<bool>::is_always_lock_free);

void Engine::prepare(double newSampleRate, int /*maximumBlockSize*/)
{
    clock.prepare(newSampleRate);
}

void Engine::setProject(const Project& /*snapshot*/)
{
}

void Engine::setInstrument(int channelIndex, std::unique_ptr<Instrument> instrument)
{
    instruments.at(static_cast<std::size_t>(channelIndex)) = std::move(instrument);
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
    if (!playing)
    {
        return;
    }

    const int eventCount = clock.advance(numSamples, events);
    int cursor = 0;
    for (int i = 0; i < eventCount; ++i)
    {
        const int offset = events.at(static_cast<std::size_t>(i)).sampleOffset;
        renderSegment(buffer, cursor, offset);
        cursor = offset;
    }
    renderSegment(buffer, cursor, numSamples);
}

// Renders [start, end) with every instrument; an empty range does nothing.
void Engine::renderSegment(juce::AudioBuffer<float>& buffer, int start, int end)
{
    if (end <= start)
    {
        return;
    }

    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        const auto& instrument = instruments.at(static_cast<std::size_t>(channel));
        if (instrument)
        {
            instrument->render(buffer, start, end - start);
        }
    }
}
} // namespace beatrix
