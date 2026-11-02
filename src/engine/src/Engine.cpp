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
    for (const auto& instrument : pending.instruments)
    {
        if (instrument)
        {
            instrument->prepare(sampleRate, maximumBlockSize);
        }
    }
}

void Engine::setProject(const Project& snapshot)
{
    pending.project = snapshot;
    published.publish(pending);
}

void Engine::setInstrument(int channelIndex, std::unique_ptr<Instrument> instrument)
{
    if (channelIndex < 0 || channelIndex >= Project::maxChannels)
    {
        jassertfalse; // GCOVR_EXCL_BR_LINE: the branch that breaks into a debugger is never taken in tests
        return;
    }

    if (instrument)
    {
        instrument->prepare(sampleRate, maximumBlockSize);
    }
    pending.instruments.at(static_cast<std::size_t>(channelIndex)) = std::move(instrument);
    published.publish(pending);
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
    playing = false;
    restartRequested = true;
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
    takeNewestState();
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

    clock.setTempo(current->project.tempo());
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

Instrument* Engine::instrumentAt(int channel) const
{
    return current->instruments.at(static_cast<std::size_t>(channel)).get();
}

// Takes the newest snapshot. A note whose instrument was replaced or removed is dropped: the old instrument gets no
// more calls, and only the message thread frees it.
void Engine::takeNewestState()
{
    current = &published.read();
    for (std::size_t index = 0; index < gateOpen.size(); ++index)
    {
        if (gateOwner.at(index) != current->instruments.at(index).get())
        {
            gateOpen.at(index) = false;
        }
    }
}

// Hands every instrument its channel of the current project, once per block and before any note.
void Engine::updateInstruments()
{
    const Project& project = current->project;
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        Instrument* instrument = instrumentAt(channel);
        if (instrument != nullptr)
        {
            instrument->update(project.channel(channel));
        }
    }
}

// Closes the gates that are open, then opens those of the channels whose step is on.
void Engine::startStep(int step)
{
    const Project& project = current->project;
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        const auto index = static_cast<std::size_t>(channel);
        Instrument* instrument = instrumentAt(channel);
        if (instrument == nullptr)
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
        gateOwner.at(index) = instrument;
        if (isOn)
        {
            instrument->noteOn();
        }
    }
}

// takeNewestState() closed the gates whose instrument is gone, so no instrument is missing here.
void Engine::releaseGates()
{
    for (std::size_t index = 0; index < gateOpen.size(); ++index)
    {
        if (gateOpen.at(index))
        {
            current->instruments.at(index)->noteOff();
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

    for (int channel = 0; channel < current->project.channelCount(); ++channel)
    {
        Instrument* instrument = instrumentAt(channel);
        if (instrument != nullptr)
        {
            instrument->render(buffer, start, end - start);
        }
    }
}
} // namespace beatrix
