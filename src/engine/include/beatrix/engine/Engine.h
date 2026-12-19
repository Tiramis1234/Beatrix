#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/engine/MixerTrackProcessor.h>
#include <beatrix/engine/PeakMeter.h>
#include <beatrix/engine/RealtimeSnapshot.h>
#include <beatrix/engine/StepClock.h>
#include <beatrix/model/Pattern.h>
#include <beatrix/model/Project.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>

namespace beatrix
{
// Renders a project: at every active step it starts the instrument of the channel, and it mixes their output with
// the volume of each channel and of the master. Channels that mute or solo silence keep playing but are faded out.
//
// render() runs on the audio thread and does not lock, allocate, free or do I/O. Every other function runs on the
// message thread and may be called while render() runs, except prepare(), which the audio device calls while no block
// is being rendered. setProject() and setInstrument() publish a new snapshot of the project and the instruments
// (ADR-0024); render() takes the newest one at the start of each block. Only the message thread copies and destroys
// snapshots, so a replaced instrument is freed there, by the next change after the audio thread has left it.
class Engine
{
public:
    Engine();
    // Also prepares the instruments and the mixer, and allocates the channel buffers. Until it is called the engine
    // assumes 44.1 kHz and blocks of 512 samples.
    void prepare(double sampleRate, int maximumBlockSize);
    // Channels beyond the project's are not played.
    void setProject(const Project& snapshot);
    // Takes over the instrument and prepares it right away; a channel without an instrument stays silent. The old
    // instrument gets no more calls once the audio thread has taken the new one, so a note it was playing is dropped.
    // An invalid channel index is ignored and the instrument is destroyed.
    void setInstrument(int channelIndex, std::unique_ptr<Instrument> instrument);
    // Starts at step 1; does nothing while playing.
    void play();
    // The next play() starts at step 1 again. The notes that are still open, previews included, get noteOff at the
    // next render(), which then renders only channels previewed after the stop. Stopping a stopped engine has no
    // visible effect.
    void stop();
    [[nodiscard]] bool isPlaying() const;
    // The step (0 to the project's step count - 1) that started last, 0 right after play(), or -1 when stopped. After a
    // quick stop() and play() it may show the previous step until the next block starts.
    [[nodiscard]] int playheadStep() const;
    // Plays the channel once, outside the pattern, from the start of the next block. While stopped only the previewed
    // channels are rendered: the note lasts one step at the project's tempo and its tail plays on until stop() or
    // play(). While playing the next step ends the note, like a step of the pattern. Previewing again restarts the
    // note; a channel without an instrument or beyond the project stays silent, and an invalid index is ignored.
    void previewChannel(int channelIndex);
    // Clears the first numSamples samples of the buffer, then writes the mix to its channels 0 and 1: every instrument
    // renders into its own buffer, the volume of its channel is applied, the channels are summed and the master volume
    // is applied last. numSamples must not exceed the block size given to prepare() or the buffer's size. A block may
    // start at most maxStepEventsPerBlock steps; the clock drops the ones beyond that.
    void render(juce::AudioBuffer<float>& buffer, int numSamples);

    // The level meters, for the message thread: the stereo peaks of each channel after its volume and pan, and of the
    // master after the master volume, measured in render(). Each call returns the peak since the previous call and
    // starts the next one from silence, so a track must have one reader. A channel without an instrument, or an
    // invalid index, has no peak. There is no limiter, so the master can go above 1.0 (0 dBFS); that latches
    // masterClipped() until resetMasterClip().
    [[nodiscard]] StereoPeak trackPeak(int channelIndex) const;
    [[nodiscard]] StereoPeak masterPeak() const;
    [[nodiscard]] bool masterClipped() const;
    void resetMasterClip();

private:
    using Instruments = std::array<std::shared_ptr<Instrument>, Project::maxChannels>;

    // What the message thread hands to the audio thread.
    struct State
    {
        Project project;
        Instruments instruments;
    };

    [[nodiscard]] Instrument* instrumentAt(int channel) const;
    void takeNewestState();
    void prepareMixer();
    void resetMixer();
    void clearChannelBuffers(int numSamples);
    void renderSegment(int start, int end);
    void mixChannels(juce::AudioBuffer<float>& buffer, int numSamples);
    void updateInstruments();
    void startStep(int step);
    void releaseGates();
    void resetInstruments();
    void startPreviews(std::uint32_t requests);
    void renderPreviews(juce::AudioBuffer<float>& buffer, int numSamples, std::uint32_t requests);
    void renderPreview(int channel, int numSamples);

    // Message thread
    double sampleRate = 44100.0; // the same defaults as StepClock, until prepare() is called
    int maximumBlockSize = 512;
    State pending; // the state the next snapshot publishes
    RealtimeSnapshot<State> published;

    // Audio thread, apart from the atomics
    const State* current = nullptr; // the snapshot of the block being rendered
    std::atomic<bool> playing{false};
    std::atomic<bool> restartRequested{false};     // set by stop(), handled at the start of the next render()
    std::atomic<int> playhead{-1};                 // the step that started last; only meaningful while playing
    std::atomic<std::uint32_t> previewRequests{0}; // one bit per channel, set by previewChannel()
    StepClock clock;
    std::array<juce::AudioBuffer<float>, Project::maxChannels> channelBuffers; // stereo, one block each
    std::array<MixerTrackProcessor, Project::maxChannels> channelProcessors;
    MixerTrackProcessor masterProcessor{false};
    std::array<PeakMeter, Project::maxChannels> trackMeters; // written by the audio thread, read by the GUI
    PeakMeter masterMeter;
    std::array<const Instrument*, Project::maxChannels> gateOwner{};  // the instrument gateOpen refers to
    std::array<bool, Project::maxChannels> gateOpen{};                // noteOn sent and noteOff not yet
    std::array<bool, Project::maxChannels> previewing{};              // rendered while stopped, until the next stop()
    std::array<std::int64_t, Project::maxChannels> previewGateLeft{}; // samples until a preview's noteOff while stopped
    std::array<StepEvent, maxStepEventsPerBlock> events{};
};
} // namespace beatrix
