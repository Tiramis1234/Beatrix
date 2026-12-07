#include <beatrix/engine/Engine.h>
#include <beatrix/gui/AudioHost.h>
#include <beatrix/gui/EngineTransport.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "../unit/support/FakeInstrument.h"
#include "support/FakeAudioDevice.h"

namespace
{
using beatrix::test::FakeAudioDevice;
using beatrix::test::FakeInstrument;

constexpr float fakeLevel = 0.25F;
constexpr int blockSize = 512;

// Renders the engine the way the audio device does, in blocks of 512 samples.
void renderSamples(beatrix::Engine& engine, int numSamples)
{
    juce::AudioBuffer<float> buffer(2, blockSize);
    for (int done = 0; done < numSamples; done += blockSize)
    {
        engine.render(buffer, blockSize);
    }
}

// The master is 6 dB down so the project's mixer values are audible. Pan is not applied until #38.
void setMixerValues(beatrix::ProjectDocument& document)
{
    document.modify(
        [](beatrix::Project& project)
        {
            for (int channel = 0; channel < project.channelCount(); ++channel)
            {
                project.channel(channel).setMixer({0.0F, 0.0F, false, false});
            }
            project.setMaster({-6.0F, 0.0F, false, false});
        });
}

void setFakeInstruments(beatrix::Engine& engine)
{
    for (int channel = 0; channel < beatrix::Project::maxChannels; ++channel)
    {
        engine.setInstrument(channel, std::make_unique<FakeInstrument>(fakeLevel));
    }
}

// A host that plays a FakeInstrument on every channel of a document with audible mixer values.
struct HostFixture
{
    HostFixture()
    {
        setMixerValues(document);
        setFakeInstruments(host.engine());
        host.engine().play();
    }

    beatrix::ProjectDocument document;
    beatrix::AudioHost host{document};
    FakeAudioDevice device{44100.0, blockSize};
};

// What an engine renders for the project when the same fake instruments play on every channel.
juce::AudioBuffer<float> referenceBlock(const beatrix::Project& project, int numSamples)
{
    beatrix::Engine engine;
    engine.prepare(44100.0, blockSize);
    engine.setProject(project);
    setFakeInstruments(engine);
    engine.play();
    juce::AudioBuffer<float> buffer(2, numSamples);
    engine.render(buffer, numSamples);
    return buffer;
}

// The device callback, with an output that starts out full of garbage so that what the host leaves alone shows.
juce::AudioBuffer<float> runCallback(beatrix::AudioHost& host, int numChannels, int numSamples)
{
    juce::AudioBuffer<float> output(numChannels, numSamples);
    for (int channel = 0; channel < numChannels; ++channel)
    {
        juce::FloatVectorOperations::fill(output.getWritePointer(channel), 9.0F, numSamples);
    }
    host.audioDeviceIOCallbackWithContext(nullptr, 0, output.getArrayOfWritePointers(), numChannels, numSamples, {});
    return output;
}

bool sameSamples(const juce::AudioBuffer<float>& first, int firstChannel, const juce::AudioBuffer<float>& second,
                 int secondChannel)
{
    if (first.getNumSamples() != second.getNumSamples())
    {
        return false;
    }
    for (int sample = 0; sample < first.getNumSamples(); ++sample)
    {
        if (first.getSample(firstChannel, sample) != second.getSample(secondChannel, sample))
        {
            return false;
        }
    }
    return true;
}

float peak(const juce::AudioBuffer<float>& buffer, int channel)
{
    return buffer.getMagnitude(channel, 0, buffer.getNumSamples());
}
// A sample of constant level, long enough to sound through the first block.
std::shared_ptr<const juce::AudioBuffer<float>> constantSample(float level)
{
    auto sample = std::make_shared<juce::AudioBuffer<float>>(1, blockSize * 2);
    juce::FloatVectorOperations::fill(sample->getWritePointer(0), level, sample->getNumSamples());
    return sample;
}

// Channel 0 plays on step 1 with audible mixer values, and the engine is playing.
void playFirstChannelOnStepOne(beatrix::ProjectDocument& document, beatrix::AudioHost& host)
{
    setMixerValues(document);
    document.modify([](beatrix::Project& project) { project.channel(0).pattern().setStep(0, true); });
    host.engine().play();
}

// A named function, not a lambda: clang-format versions disagree on multi-line lambdas in a call.
void makeFirstChannelAMutedSynth(beatrix::Project& project)
{
    auto& channel = project.channel(0);
    channel.setInstrument(beatrix::InstrumentType::synth);
    auto synth = channel.synth();
    synth.gainDb = beatrix::minGainDb;
    channel.setSynth(synth);
}
} // namespace

TEST_CASE("transport_play_starts_the_engine")
{
    beatrix::Engine engine;
    beatrix::EngineTransport transport(engine);
    REQUIRE_FALSE(engine.isPlaying());

    transport.play();

    CHECK(engine.isPlaying());
    CHECK(transport.isPlaying());
    CHECK(transport.playheadStep() == 0);
}

TEST_CASE("transport_stop_stops_the_engine")
{
    beatrix::Engine engine;
    beatrix::EngineTransport transport(engine);
    engine.play();

    transport.stop();

    CHECK_FALSE(engine.isPlaying());
    CHECK_FALSE(transport.isPlaying());
    CHECK(transport.playheadStep() == -1);
}

TEST_CASE("transport_shows_the_step_the_engine_is_playing")
{
    beatrix::Engine engine;
    beatrix::EngineTransport transport(engine);
    transport.play();

    renderSamples(engine, 6144); // step 2 starts at 5512.5 samples at 120 BPM and 44.1 kHz

    CHECK(transport.playheadStep() == 1);
}

TEST_CASE("transport_preview_plays_the_channel_once")
{
    beatrix::Engine engine;
    auto fake = std::make_unique<FakeInstrument>(fakeLevel);
    FakeInstrument& reference = *fake;
    engine.setInstrument(2, std::move(fake));
    beatrix::EngineTransport transport(engine);

    transport.previewChannel(2);
    renderSamples(engine, 6144); // one step lasts 5512.5 samples at 120 BPM and 44.1 kHz

    CHECK(reference.noteOnSamples() == std::vector<std::int64_t>{0});
    CHECK(reference.noteOffSamples() == std::vector<std::int64_t>{5513});
    CHECK_FALSE(transport.isPlaying());
}

TEST_CASE("audio_host_renders_the_engine_in_the_device_callback")
{
    HostFixture fixture;
    fixture.host.audioDeviceAboutToStart(&fixture.device);

    const auto output = runCallback(fixture.host, 2, blockSize);

    const auto expected = referenceBlock(fixture.document.project(), blockSize);
    CHECK(peak(output, 0) > 0.1F);
    CHECK(sameSamples(output, 0, expected, 0));
    CHECK(sameSamples(output, 1, expected, 1));
}

TEST_CASE("device_callback_renders_only_the_samples_it_is_asked_for")
{
    HostFixture fixture;
    fixture.host.audioDeviceAboutToStart(&fixture.device);

    const auto output = runCallback(fixture.host, 2, 128);

    const auto expected = referenceBlock(fixture.document.project(), 128);
    CHECK(sameSamples(output, 0, expected, 0));
    CHECK(sameSamples(output, 1, expected, 1));
}

TEST_CASE("audio_host_plays_the_project_it_is_given")
{
    beatrix::ProjectDocument document;
    setMixerValues(document);
    beatrix::AudioHost host(document);
    setFakeInstruments(host.engine());
    host.engine().play();
    FakeAudioDevice device(44100.0, blockSize);
    host.audioDeviceAboutToStart(&device);

    const auto output = runCallback(host, 2, blockSize);

    // The engine renders the document's panning and master volume, so the bridge has handed them over.
    const auto expected = referenceBlock(document.project(), blockSize);
    CHECK(sameSamples(output, 0, expected, 0));
    CHECK(peak(output, 0) < fakeLevel * 8.0F); // eight channels at 0.25 would be 2.0 without the master volume
}

TEST_CASE("mono_device_gets_the_left_channel")
{
    HostFixture fixture;
    fixture.host.audioDeviceAboutToStart(&fixture.device);

    const auto output = runCallback(fixture.host, 1, blockSize);

    const auto expected = referenceBlock(fixture.document.project(), blockSize);
    CHECK(sameSamples(output, 0, expected, 0));
}

TEST_CASE("device_channels_beyond_the_stereo_pair_are_silent")
{
    HostFixture fixture;
    fixture.host.audioDeviceAboutToStart(&fixture.device);

    const auto output = runCallback(fixture.host, 4, blockSize);

    const auto expected = referenceBlock(fixture.document.project(), blockSize);
    CHECK(sameSamples(output, 0, expected, 0));
    CHECK(sameSamples(output, 1, expected, 1));
    CHECK(peak(output, 2) == 0.0F);
    CHECK(peak(output, 3) == 0.0F);
}

TEST_CASE("null_device_channels_are_skipped")
{
    HostFixture fixture;
    fixture.host.audioDeviceAboutToStart(&fixture.device);
    juce::AudioBuffer<float> left(1, blockSize);
    juce::FloatVectorOperations::fill(left.getWritePointer(0), 9.0F, blockSize);
    std::array<float*, 2> channels{left.getWritePointer(0), nullptr};

    fixture.host.audioDeviceIOCallbackWithContext(nullptr, 0, channels.data(), 2, blockSize, {});

    const auto expected = referenceBlock(fixture.document.project(), blockSize);
    CHECK(sameSamples(left, 0, expected, 0));
}

TEST_CASE("device_restart_prepares_the_engine_again")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    auto fake = std::make_unique<FakeInstrument>();
    auto& instrument = *fake;
    host.engine().setInstrument(0, std::move(fake));

    FakeAudioDevice first(44100.0, blockSize);
    host.audioDeviceAboutToStart(&first);
    const int afterFirst = instrument.prepareCalls;

    FakeAudioDevice second(48000.0, 256);
    host.audioDeviceAboutToStart(&second);

    CHECK(instrument.prepareCalls == afterFirst + 1);
    CHECK(instrument.preparedSampleRate == 48000.0);
    CHECK(instrument.preparedMaximumBlockSize == 256);
}

TEST_CASE("changing_instrument_type_rebuilds_the_instrument")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    bool destroyed = false;
    host.engine().setInstrument(0, std::make_unique<FakeInstrument>(0.0F, &destroyed));

    document.modify([](beatrix::Project& project)
                    { project.channel(0).setInstrument(beatrix::InstrumentType::synth); });

    CHECK(destroyed);
}

TEST_CASE("changing_mixer_does_not_rebuild_the_instrument")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    bool destroyed = false;
    host.engine().setInstrument(0, std::make_unique<FakeInstrument>(0.0F, &destroyed));

    document.modify([](beatrix::Project& project) { project.channel(0).setMixer({-6.0F, 0.0F, false, false}); });

    CHECK_FALSE(destroyed);
}

TEST_CASE("removing_a_channel_drops_its_instrument")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    bool destroyed = false;
    host.engine().setInstrument(7, std::make_unique<FakeInstrument>(0.0F, &destroyed));

    document.modify([](beatrix::Project& project) { project.removeChannel(7); });

    CHECK(destroyed);
}

TEST_CASE("transport_bar_play_starts_the_engine")
{
    beatrix::MainComponent main;
    auto* play = dynamic_cast<juce::Button*>(main.transportBar().findChildWithID("play"));
    REQUIRE(play != nullptr);
    REQUIRE(play->onClick != nullptr);

    play->onClick();

    CHECK(main.audioHost().engine().isPlaying());
}

TEST_CASE("set_sample_plays_the_sample_on_a_sampler_channel")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    FakeAudioDevice device(44100.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    playFirstChannelOnStepOne(document, host);

    host.setSample(0, constantSample(0.5F));

    const auto output = runCallback(host, 2, blockSize);
    CHECK(peak(output, 0) > 0.1F);
    CHECK(peak(output, 1) > 0.1F);
}

TEST_CASE("sampler_channel_without_a_sample_is_silent")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    FakeAudioDevice device(44100.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    playFirstChannelOnStepOne(document, host);
    host.setSample(0, constantSample(0.5F));

    host.setSample(0, nullptr);

    const auto output = runCallback(host, 2, blockSize);
    CHECK(peak(output, 0) == 0.0F);
}

TEST_CASE("sample_survives_an_instrument_rebuild")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    FakeAudioDevice device(44100.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    playFirstChannelOnStepOne(document, host);
    host.setSample(0, constantSample(0.5F));

    // Removing the last channel rebuilds every instrument.
    document.modify([](beatrix::Project& project) { project.removeChannel(7); });

    const auto output = runCallback(host, 2, blockSize);
    CHECK(peak(output, 0) > 0.1F);
}

TEST_CASE("sample_on_a_synth_channel_waits_until_it_becomes_a_sampler")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    FakeAudioDevice device(44100.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    playFirstChannelOnStepOne(document, host);
    document.modify(makeFirstChannelAMutedSynth); // any sound would come from the sample

    host.setSample(0, constantSample(0.5F));
    CHECK(peak(runCallback(host, 2, blockSize), 0) == 0.0F);

    host.engine().stop();
    document.modify([](beatrix::Project& project)
                    { project.channel(0).setInstrument(beatrix::InstrumentType::sampler); });
    host.engine().play();
    CHECK(peak(runCallback(host, 2, blockSize), 0) > 0.1F);
}

TEST_CASE("set_sample_ignores_an_invalid_channel")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    FakeAudioDevice device(44100.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    playFirstChannelOnStepOne(document, host);

    host.setSample(-1, constantSample(0.5F));
    host.setSample(beatrix::Project::maxChannels, constantSample(0.5F));

    CHECK(peak(runCallback(host, 2, blockSize), 0) == 0.0F);
}

TEST_CASE("sample_rate_follows_the_device")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    CHECK(host.sampleRate() == 44100.0);

    FakeAudioDevice device(48000.0, blockSize);
    host.audioDeviceAboutToStart(&device);

    CHECK(host.sampleRate() == 48000.0);
}

TEST_CASE("set_sample_keeps_the_instrument_of_a_synth_channel")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    document.modify([](beatrix::Project& project)
                    { project.channel(0).setInstrument(beatrix::InstrumentType::synth); });
    bool destroyed = false;
    host.engine().setInstrument(0, std::make_unique<FakeInstrument>(0.0F, &destroyed));

    host.setSample(0, constantSample(0.5F));

    CHECK_FALSE(destroyed);
}

TEST_CASE("sample_rate_change_calls_the_handler_on_the_message_thread")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    std::vector<double> changes;
    host.setSampleRateChangeHandler([&changes](double newSampleRate) { changes.push_back(newSampleRate); });

    FakeAudioDevice device(48000.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    REQUIRE(changes.empty()); // the device may start on another thread, so the change is posted

    host.dispatchPendingMessages();

    REQUIRE(changes.size() == 1);
    CHECK(changes.at(0) == 48000.0);
}

TEST_CASE("restart_at_the_same_sample_rate_does_not_call_the_handler")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);
    int calls = 0;
    host.setSampleRateChangeHandler([&calls](double /*newSampleRate*/) { ++calls; });

    FakeAudioDevice device(44100.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    host.dispatchPendingMessages();
    FakeAudioDevice smallerBlocks(44100.0, 256);
    host.audioDeviceAboutToStart(&smallerBlocks);
    host.dispatchPendingMessages();

    CHECK(calls == 0);
}

TEST_CASE("sample_rate_change_without_a_handler_is_ignored")
{
    beatrix::ProjectDocument document;
    beatrix::AudioHost host(document);

    FakeAudioDevice device(48000.0, blockSize);
    host.audioDeviceAboutToStart(&device);
    host.dispatchPendingMessages();

    CHECK(host.sampleRate() == 48000.0);
}
