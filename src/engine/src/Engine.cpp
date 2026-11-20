#include <beatrix/engine/Engine.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerRules.h>
#include <beatrix/model/MixerTrack.h>

#include <juce_core/juce_core.h>

#include <atomic>
#include <cstddef>
#include <utility>

namespace beatrix
{
// What the message thread shares with the audio thread must never block it.
static_assert(std::atomic<bool>::is_always_lock_free && std::atomic<int>::is_always_lock_free);

Engine::Engine()
{
    prepareMixer();
}

void Engine::prepare(double newSampleRate, int newMaximumBlockSize)
{
    sampleRate = newSampleRate;
    maximumBlockSize = newMaximumBlockSize;
    clock.prepare(newSampleRate);
    prepareMixer();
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
        // Forget the gains of the last playback, so mute, solo and volume changed while stopped apply at once.
        resetMixer();
    }

    if (!playing)
    {
        return;
    }

    clock.setTempo(current->project.tempo());
    updateInstruments();
    clearChannelBuffers(numSamples);

    const int eventCount = clock.advance(numSamples, events);
    int cursor = 0;
    for (int i = 0; i < eventCount; ++i)
    {
        const StepEvent& event = events.at(static_cast<std::size_t>(i));
        renderSegment(cursor, event.sampleOffset);
        cursor = event.sampleOffset;
        startStep(event.step);
        playhead = event.step;
    }
    renderSegment(cursor, numSamples);
    mixChannels(buffer, numSamples);
}

// Gives every mixer processor the sample rate and every channel a stereo buffer of one block. This is the only place
// that allocates, and it never runs on the audio thread while a block is rendered.
void Engine::prepareMixer()
{
    for (auto& channelBuffer : channelBuffers)
    {
        channelBuffer.setSize(2, maximumBlockSize);
    }
    for (auto& processor : channelProcessors)
    {
        processor.prepare(sampleRate);
    }
    masterProcessor.prepare(sampleRate);
}

void Engine::resetMixer()
{
    for (auto& processor : channelProcessors)
    {
        processor.reset();
    }
    masterProcessor.reset();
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

// The instruments add to their buffers, so the part of the block they will render starts from silence. Every channel
// is cleared, with or without an instrument, so no buffer ever holds old samples.
void Engine::clearChannelBuffers(int numSamples)
{
    for (int channel = 0; channel < current->project.channelCount(); ++channel)
    {
        channelBuffers.at(static_cast<std::size_t>(channel)).clear(0, numSamples);
    }
}

// Renders [start, end) with every instrument into the buffer of its channel; an empty range does nothing.
void Engine::renderSegment(int start, int end)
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
            instrument->render(channelBuffers.at(static_cast<std::size_t>(channel)), start, end - start);
        }
    }
}

// Applies the volume of each channel, adds the channels to the output, then applies the master volume to the sum. A
// channel that mute or solo silences gets the volume minGainDb, so it fades out and back in like a volume change.
void Engine::mixChannels(juce::AudioBuffer<float>& buffer, int numSamples)
{
    const Project& project = current->project;
    const bool anySoloed = anyChannelSoloed(project);
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        if (instrumentAt(channel) != nullptr)
        {
            const auto index = static_cast<std::size_t>(channel);
            auto& channelBuffer = channelBuffers.at(index);
            MixerTrack track = project.channel(channel).mixer();
            if (!isAudible(track, anySoloed))
            {
                track.volumeDb = minGainDb;
            }
            channelProcessors.at(index).process(channelBuffer, 0, numSamples, track);
            buffer.addFrom(0, 0, channelBuffer, 0, 0, numSamples);
            buffer.addFrom(1, 0, channelBuffer, 1, 0, numSamples);
        }
    }
    masterProcessor.process(buffer, 0, numSamples, project.master());
}
} // namespace beatrix
