#include <beatrix/engine/Engine.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerRules.h>
#include <beatrix/model/MixerTrack.h>

#include <juce_core/juce_core.h>

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace beatrix
{
// What the message thread shares with the audio thread must never block it.
static_assert(std::atomic<bool>::is_always_lock_free && std::atomic<int>::is_always_lock_free &&
              std::atomic<std::uint32_t>::is_always_lock_free);
static_assert(Project::maxChannels <= 32); // previewRequests has one bit per channel

namespace
{
std::uint32_t bitOf(int channel)
{
    return std::uint32_t{1} << static_cast<std::uint32_t>(channel);
}
} // namespace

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

void Engine::previewChannel(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= Project::maxChannels)
    {
        return;
    }
    previewRequests.fetch_or(bitOf(channelIndex));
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
        endPreviews();
    }

    // Taken after the restart, so a preview asked for right after stop() still plays.
    const std::uint32_t requests = previewRequests.exchange(0);
    if (!playing)
    {
        renderPreviews(buffer, numSamples, requests);
        return;
    }

    clock.setTempo(current->project.tempo());
    updateInstruments();
    startPreviews(requests);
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
    mixChannels(buffer, numSamples, false);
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

// A stop ends every preview: the gates are already closed, and the channels no longer render while stopped.
void Engine::endPreviews()
{
    previewing.fill(false);
}

// Starts the requested previews. An open gate is closed first; the new one lasts one step at the project tempo.
void Engine::startPreviews(std::uint32_t requests)
{
    const Project& project = current->project;
    const auto gateLength = static_cast<int>(std::ceil(clock.stepLength(project.tempo())));
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        Instrument* instrument = instrumentAt(channel);
        if ((requests & bitOf(channel)) == 0 || instrument == nullptr)
        {
            continue;
        }

        const auto index = static_cast<std::size_t>(channel);
        if (gateOpen.at(index))
        {
            instrument->noteOff();
        }
        instrument->noteOn();
        gateOpen.at(index) = true;
        gateOwner.at(index) = instrument;
        previewing.at(index) = true;
        previewGateLeft.at(index) = gateLength;
    }
}

// While stopped only the previewed channels render and are mixed. Without any, nothing is called and the buffer stays
// cleared, as before previews existed.
void Engine::renderPreviews(juce::AudioBuffer<float>& buffer, int numSamples, std::uint32_t requests)
{
    const Project& project = current->project;
    bool anyPreview = false;
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        Instrument* instrument = instrumentAt(channel);
        const bool previewed = previewing.at(static_cast<std::size_t>(channel)) || (requests & bitOf(channel)) != 0;
        if (previewed && instrument != nullptr)
        {
            instrument->update(project.channel(channel)); // before any note, as in playback
            anyPreview = true;
        }
    }
    if (!anyPreview)
    {
        return;
    }

    startPreviews(requests);
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        if (previewing.at(static_cast<std::size_t>(channel)) && instrumentAt(channel) != nullptr)
        {
            renderPreview(channel, numSamples);
        }
    }
    mixChannels(buffer, numSamples, true);
}

// Renders one block of a stopped preview into its channel buffer. The gate closes on the exact sample one step after
// noteOn; the instrument keeps rendering afterwards, so a one-shot sample plays to its end.
void Engine::renderPreview(int channel, int numSamples)
{
    const auto index = static_cast<std::size_t>(channel);
    Instrument* instrument = instrumentAt(channel);
    auto& channelBuffer = channelBuffers.at(index);
    int& gateLeft = previewGateLeft.at(index);
    channelBuffer.clear(0, numSamples);

    if (gateOpen.at(index) && gateLeft <= numSamples)
    {
        instrument->render(channelBuffer, 0, gateLeft);
        instrument->noteOff();
        gateOpen.at(index) = false;
        if (gateLeft < numSamples)
        {
            instrument->render(channelBuffer, gateLeft, numSamples - gateLeft);
        }
        return;
    }
    instrument->render(channelBuffer, 0, numSamples);
    gateLeft -= numSamples;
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
// channel that mute or solo silences gets the volume minGainDb, so it fades out and back in like a volume change. With
// previewsOnly, only the previewed channels are mixed: the others did not render this block.
void Engine::mixChannels(juce::AudioBuffer<float>& buffer, int numSamples, bool previewsOnly)
{
    const Project& project = current->project;
    const bool anySoloed = anyChannelSoloed(project);
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        const auto index = static_cast<std::size_t>(channel);
        if (instrumentAt(channel) != nullptr && (!previewsOnly || previewing.at(index)))
        {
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
