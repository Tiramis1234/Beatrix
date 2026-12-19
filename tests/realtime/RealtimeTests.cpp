#include <beatrix/engine/Engine.h>
#include <beatrix/engine/InstrumentFactory.h>
#include <beatrix/engine/SamplerInstrument.h>
#include <beatrix/gui/AudioHost.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Pattern.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "../gui/support/FakeAudioDevice.h"
#include "RealtimeGuard.h"

namespace
{
using beatrix::test::FakeAudioDevice;
using beatrix::test::RealtimeGuard;

constexpr double sampleRate = 48000.0;
constexpr int blockSize = 512;
// One pattern at 120 BPM and 48 kHz lasts 16 steps of 6000 samples; two of them wrap the pattern once.
constexpr int twoPatterns = 2 * 16 * 6000;
constexpr int synthChannels = 4; // the last four channels play the synth, the others the sampler

// A short decaying noise burst: long enough to span several blocks, so voices end in the middle of a block.
std::shared_ptr<const juce::AudioBuffer<float>> drumSample()
{
    auto sample = std::make_shared<juce::AudioBuffer<float>>(2, 3000);
    juce::Random random(42);
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = 0; i < sample->getNumSamples(); ++i)
        {
            const float decay = 1.0F - (static_cast<float>(i) / static_cast<float>(sample->getNumSamples()));
            sample->setSample(channel, i, (random.nextFloat() * 2.0F - 1.0F) * decay);
        }
    }
    return sample;
}

// Every channel has steps on, the first ones play samplers and the last ones synths with an envelope and a filter,
// and every track has its own volume and pan.
beatrix::Project busyProject()
{
    beatrix::Project project;
    for (int index = 0; index < project.channelCount(); ++index)
    {
        auto& channel = project.channel(index);
        const bool synth = index >= project.channelCount() - synthChannels;
        // A synth on every step retriggers a note that still sounds, so the declick runs too.
        for (int step = synth ? 0 : index % 3; step < beatrix::Project::defaultStepCount; step += synth ? 1 : 2)
        {
            channel.pattern().setStep(step, true);
        }
        channel.setMixer(
            {.volumeDb = -3.0F * static_cast<float>(index % 3), .pan = (static_cast<float>(index) / 4.0F) - 1.0F});
        if (synth)
        {
            channel.setInstrument(beatrix::InstrumentType::synth);
            beatrix::SynthParams params;
            params.attackMs = 2.0F;
            params.decayMs = 40.0F;
            params.sustain = 0.5F;
            params.releaseMs = 80.0F;
            params.cutoffHz = 1200.0F;
            params.resonance = 0.6F;
            params.note = 40 + (index * 5);
            channel.setSynth(params);
        }
    }
    project.setMaster({.volumeDb = -6.0F});
    return project;
}

// The same project played differently: another tempo and steps, a muted and a soloed track.
beatrix::Project changedProject()
{
    auto project = busyProject();
    project.setTempo(97.5);
    project.channel(0).pattern().setStep(1, true);
    auto muted = project.channel(1).mixer();
    muted.mute = true;
    project.channel(1).setMixer(muted);
    auto soloed = project.channel(5).mixer();
    soloed.solo = true;
    project.channel(5).setMixer(soloed);
    return project;
}

void setInstruments(beatrix::Engine& engine, const beatrix::Project& project,
                    const std::shared_ptr<const juce::AudioBuffer<float>>& sample)
{
    for (int index = 0; index < project.channelCount(); ++index)
    {
        auto instrument = beatrix::createInstrument(project.channel(index));
        if (auto* sampler = dynamic_cast<beatrix::SamplerInstrument*>(instrument.get()))
        {
            sampler->setSample(sample);
        }
        engine.setInstrument(index, std::move(instrument));
    }
}

// Renders numSamples in device blocks under a guard and returns the allocations it counted.
int allocationsWhileRendering(beatrix::Engine& engine, juce::AudioBuffer<float>& buffer, int numSamples)
{
    const RealtimeGuard guard;
    for (int done = 0; done < numSamples; done += blockSize)
    {
        engine.render(buffer, blockSize);
    }
    return guard.allocations();
}

// What the audio device hands the callback: more outputs than the engine's stereo pair, so the extra ones are cleared.
struct DeviceOutputs
{
    DeviceOutputs() : buffer(numChannels, blockSize)
    {
        for (int channel = 0; channel < numChannels; ++channel)
        {
            pointers.at(static_cast<std::size_t>(channel)) = buffer.getWritePointer(channel);
        }
    }

    static constexpr int numChannels = 4;
    juce::AudioBuffer<float> buffer;
    std::array<float*, numChannels> pointers{};
};

// Calls the device callback for numSamples in device blocks under a guard and returns the allocations it counted.
int allocationsInCallbacks(beatrix::AudioHost& host, DeviceOutputs& outputs, int numSamples)
{
    const juce::AudioIODeviceCallbackContext context{};
    const RealtimeGuard guard;
    for (int done = 0; done < numSamples; done += blockSize)
    {
        host.audioDeviceIOCallbackWithContext(nullptr, 0, outputs.pointers.data(), DeviceOutputs::numChannels,
                                              blockSize, context);
    }
    return guard.allocations();
}

void replaceProject(beatrix::ProjectDocument& document, const beatrix::Project& replacement)
{
    document.modify([&replacement](beatrix::Project& project) { project = replacement; });
}
} // namespace

TEST_CASE("guard_catches_an_allocation", "[realtime]")
{
    int counted = 0;
    {
        const RealtimeGuard guard;
        const auto value = std::make_unique<int>(7);
        counted = guard.allocations();
    }

    CHECK(counted == 1);
}

TEST_CASE("guard_counts_only_inside_its_scope", "[realtime]")
{
    {
        const RealtimeGuard earlier;
    }
    const auto before = std::make_unique<int>(1);
    int counted = -1;
    {
        const RealtimeGuard guard;
        counted = guard.allocations();
    }
    const auto after = std::make_unique<int>(2);

    CHECK(counted == 0);
}

TEST_CASE("guard_catches_array_and_aligned_allocations", "[realtime]")
{
    // 64 bytes at 64-byte alignment, so the compiler adds no padding.
    struct alignas(64) Aligned
    {
        std::array<float, 16> values{};
    };
    int counted = 0;
    {
        const RealtimeGuard guard;
        const auto array = std::make_unique<float[]>(16); // NOLINT(*-avoid-c-arrays): the array form of new
        const auto aligned = std::make_unique<Aligned>();
        counted = guard.allocations();
    }

    CHECK(counted == 2);
}

TEST_CASE("engine_render_does_not_allocate", "[realtime]")
{
    const auto sample = drumSample();
    const auto project = busyProject();
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    engine.setProject(project);
    setInstruments(engine, project, sample);
    juce::AudioBuffer<float> buffer(2, blockSize);
    int allocations = 0;

    engine.play();
    allocations += allocationsWhileRendering(engine, buffer, twoPatterns);
    engine.setProject(changedProject()); // message thread, between blocks
    allocations += allocationsWhileRendering(engine, buffer, twoPatterns);
    engine.previewChannel(0);
    engine.previewChannel(project.channelCount() - 1);
    allocations += allocationsWhileRendering(engine, buffer, 8 * blockSize);
    engine.stop();
    allocations += allocationsWhileRendering(engine, buffer, 8 * blockSize);
    engine.previewChannel(2);
    engine.previewChannel(project.channelCount() - 2);
    allocations += allocationsWhileRendering(engine, buffer, 64 * blockSize);

    CHECK(allocations == 0);
}

TEST_CASE("pitched_playback_does_not_allocate", "[realtime]")
{
    const auto sample = drumSample();
    auto project = busyProject();
    const std::array pitches{beatrix::minPitchSemitones, -7.5F, 7.0F, beatrix::maxPitchSemitones};
    for (int index = 0; index < project.channelCount() - synthChannels; ++index)
    {
        auto sampler = project.channel(index).sampler();
        sampler.pitchSemitones = pitches.at(static_cast<std::size_t>(index) % pitches.size());
        project.channel(index).setSampler(sampler);
    }
    beatrix::Engine engine;
    engine.prepare(sampleRate, blockSize);
    engine.setProject(project);
    setInstruments(engine, project, sample);
    juce::AudioBuffer<float> buffer(2, blockSize);
    int allocations = 0;

    engine.play();
    allocations += allocationsWhileRendering(engine, buffer, twoPatterns);
    project.channel(0).setSampler({.samplePath = "", .gainDb = 0.0F, .pitchSemitones = 12.0F});
    engine.setProject(project); // a pitch change while the sample plays
    allocations += allocationsWhileRendering(engine, buffer, twoPatterns);

    CHECK(allocations == 0);
}

TEST_CASE("audio_callback_does_not_allocate", "[realtime]")
{
    const auto sample = drumSample();
    beatrix::ProjectDocument document;
    replaceProject(document, busyProject());
    beatrix::AudioHost host(document);
    for (int index = 0; index < document.project().channelCount() - synthChannels; ++index)
    {
        host.setSample(index, sample);
    }
    FakeAudioDevice device(sampleRate, blockSize);
    host.audioDeviceAboutToStart(&device);
    DeviceOutputs outputs;
    int allocations = 0;

    host.engine().play();
    allocations += allocationsInCallbacks(host, outputs, twoPatterns);
    replaceProject(document, changedProject()); // the GUI edits the project while it plays
    allocations += allocationsInCallbacks(host, outputs, twoPatterns);
    host.engine().stop();
    allocations += allocationsInCallbacks(host, outputs, 8 * blockSize);

    CHECK(allocations == 0);
}
