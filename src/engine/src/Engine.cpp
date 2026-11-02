#include <beatrix/engine/Engine.h>

#include <juce_core/juce_core.h>

#include <atomic>
#include <cstddef>
#include <utility>

namespace beatrix
{
// What the message thread shares with the audio thread must never block it.
static_assert(std::atomic<bool>::is_always_lock_free && std::atomic<int>::is_always_lock_free);

void Engine::prepare(double newSampleRate, int newMaximumBlockSize)
{
    sampleRate = newSampleRate;
    maximumBlockSize = newMaximumBlockSize;
    clock.prepare(newSampleRate);
    for (const auto& instrument : instruments)
    {
        if (instrument)
        {
            instrument->prepare(sampleRate, maximumBlockSize);
        }
    }
}

void Engine::setProject(const Project& snapshot)
{
    project = snapshot;
}

void Engine::setInstrument(int channelIndex, std::unique_ptr<Instrument> instrument)
{
    if (channelIndex < 0 || channelIndex >= Project::maxChannels)
    {
        jassertfalse; // GCOVR_EXCL_BR_LINE: the branch that breaks into a debugger is never taken in tests
        return;
    }

    const auto index = static_cast<std::size_t>(channelIndex);
    gateOpen.at(index) = false; // a note of the old instrument is dropped with it
    auto& slot = instruments.at(index);
    slot = std::move(instrument);
    if (slot)
    {
        slot->prepare(sampleRate, maximumBlockSize);
    }
}

void Engine::play()
{
    if (!playing)
    {
        playhead = 0;
        playing = true;
    }
}

void Engine::stop()
{
    if (playing)
    {
        playing = false;
        restartRequested = true;
    }
}

bool Engine::isPlaying() const
{
    return playing;
}

int Engine::playheadStep() const
{
    return playing ? playhead.load() : -1;
}

void Engine::render(juce::AudioBuffer<float>& buffer, int numSamples)
{
    // GCOVR_EXCL_BR_START: the failing branches only log and break into a debugger, which no test does
    jassert(numSamples <= maximumBlockSize);
    jassert(numSamples <= buffer.getNumSamples());
    jassert(buffer.getNumChannels() >= 2);
    // GCOVR_EXCL_BR_STOP

    buffer.clear(0, numSamples);
    // stop() leaves the clock alone because only the audio thread may touch it: the restart happens here.
    if (restartRequested.exchange(false))
    {
        releaseGates();
        clock.reset();
    }

    if (!playing)
    {
        return;
    }

    clock.setTempo(project.tempo());
    updateInstruments();

    const int eventCount = clock.advance(numSamples, events);
    int cursor = 0;
    for (int i = 0; i < eventCount; ++i)
    {
        const StepEvent& event = events.at(static_cast<std::size_t>(i));
        renderSegment(buffer, cursor, event.sampleOffset);
        cursor = event.sampleOffset;
        startStep(event.step);
        playhead = event.step;
    }
    renderSegment(buffer, cursor, numSamples);
}

// Hands every instrument its channel of the current project, once per block and before any note.
void Engine::updateInstruments()
{
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        const auto& instrument = instruments.at(static_cast<std::size_t>(channel));
        if (instrument)
        {
            instrument->update(project.channel(channel));
        }
    }
}

// Closes the gates that are open, then opens those of the channels whose step is on.
void Engine::startStep(int step)
{
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        const auto index = static_cast<std::size_t>(channel);
        const auto& instrument = instruments.at(index);
        if (!instrument)
        {
            continue;
        }

        // The gate lasts one step, even if the next step is off.
        if (gateOpen.at(index))
        {
            instrument->noteOff();
        }
        const bool isOn = project.channel(channel).pattern().isStepOn(step);
        gateOpen.at(index) = isOn;
        if (isOn)
        {
            instrument->noteOn();
        }
    }
}

// A gate is only open while its instrument exists, so no instrument is missing here.
void Engine::releaseGates()
{
    for (std::size_t index = 0; index < gateOpen.size(); ++index)
    {
        if (gateOpen.at(index))
        {
            instruments.at(index)->noteOff();
            gateOpen.at(index) = false;
        }
    }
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
