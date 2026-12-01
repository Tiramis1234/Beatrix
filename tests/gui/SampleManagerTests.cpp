#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/AudioHost.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/SampleManager.h>
#include <beatrix/model/DefaultProject.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <cmath>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "support/FakeAudioDevice.h"

namespace
{
using beatrix::test::FakeAudioDevice;
using Files = std::map<juce::String, juce::MemoryBlock>;

constexpr int blockSize = 512;
constexpr double rate = 44100.0;

// A channel at the centre gets cos(pi / 4) in both channels: the constant-power pan law, about -3 dB.
const float centreGain = std::cos(juce::MathConstants<float>::pi / 4.0F);

// A mono WAV of constant level, long enough to sound through the first block.
juce::MemoryBlock constantWav(float level)
{
    juce::AudioBuffer<float> audio(1, blockSize * 2);
    juce::FloatVectorOperations::fill(audio.getWritePointer(0), level, audio.getNumSamples());
    juce::MemoryBlock block;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream>(block, false);
    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(
        stream, juce::AudioFormatWriterOptions{}.withSampleRate(rate).withNumChannels(1).withBitsPerSample(24));
    REQUIRE(writer != nullptr);
    REQUIRE(writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples()));
    writer.reset(); // finishes the file
    return block;
}

// Serves kick.wav (level 0.5) and snare.wav (level 0.25) from memory and counts how often a file is opened; any
// other path cannot be opened. The opener runs on the loading thread, hence the atomic count.
struct InMemoryFiles
{
    InMemoryFiles()
    {
        files->emplace("kick.wav", constantWav(0.5F));
        files->emplace("snare.wav", constantWav(0.25F));
    }

    [[nodiscard]] beatrix::StreamOpener opener() const
    {
        return [served = files, count = opens](const juce::String& path) -> std::unique_ptr<juce::InputStream>
        {
            ++*count;
            const auto file = served->find(path);
            if (file == served->end())
            {
                return nullptr;
            }
            return std::make_unique<juce::MemoryInputStream>(file->second, true);
        };
    }

    std::shared_ptr<Files> files = std::make_shared<Files>();
    std::shared_ptr<std::atomic<int>> opens = std::make_shared<std::atomic<int>>(0);
};

void setSamplePath(beatrix::Project& project, int channel, const juce::String& path)
{
    auto sampler = project.channel(channel).sampler();
    sampler.samplePath = path;
    project.channel(channel).setSampler(sampler);
}

void setSamplePath(beatrix::ProjectDocument& document, int channel, const juce::String& path)
{
    document.modify([channel, &path](beatrix::Project& project) { setSamplePath(project, channel, path); });
}

struct LoadError
{
    int channel;
    juce::String message;
};

// A started host whose channel 0 plays on step 1, with a SampleManager over the in-memory files.
struct ManagerFixture
{
    explicit ManagerFixture(const beatrix::Project& initial = {}) : document(initial)
    {
        host.audioDeviceAboutToStart(&device);
        document.modify([](beatrix::Project& project) { project.channel(0).pattern().setStep(0, true); });
        manager.setLoadErrorHandler([this](int channel, const juce::String& message)
                                    { errors.push_back({.channel = channel, .message = message}); });
    }

    // The peak of the left output in the first block after play().
    float firstBlockPeak()
    {
        host.engine().stop();
        host.engine().play();
        juce::AudioBuffer<float> output(2, blockSize);
        host.audioDeviceIOCallbackWithContext(nullptr, 0, output.getArrayOfWritePointers(), 2, blockSize, {});
        return output.getMagnitude(0, 0, blockSize);
    }

    // The peak of the left output in the third block after play(): silent for a sample loaded at 44.1 kHz, which
    // ends with the second block, and audible for one resampled to a higher rate, which is longer.
    float thirdBlockPeak()
    {
        host.engine().stop();
        host.engine().play();
        juce::AudioBuffer<float> output(2, blockSize);
        for (int block = 0; block < 3; ++block)
        {
            host.audioDeviceIOCallbackWithContext(nullptr, 0, output.getArrayOfWritePointers(), 2, blockSize, {});
        }
        return output.getMagnitude(0, 0, blockSize);
    }

    InMemoryFiles files;
    beatrix::SampleLoader loader{files.opener()};
    beatrix::ProjectDocument document;
    beatrix::AudioHost host{document};
    FakeAudioDevice device{rate, blockSize};
    std::vector<LoadError> errors;
    beatrix::SampleManager manager{document, host, loader};
};
} // namespace

TEST_CASE("changed_sample_path_loads_the_sample")
{
    ManagerFixture fixture;
    REQUIRE(fixture.firstBlockPeak() == 0.0F);

    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() > 0.4F * centreGain);

    setSamplePath(fixture.document, 0, "snare.wav");
    fixture.manager.finishPendingLoads();

    const float snarePeak = fixture.firstBlockPeak();
    CHECK(snarePeak > 0.2F * centreGain);
    CHECK(snarePeak < 0.3F * centreGain);
    CHECK(fixture.errors.empty());
}

TEST_CASE("failed_load_leaves_the_channel_silent")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();
    REQUIRE(fixture.firstBlockPeak() > 0.4F * centreGain);

    setSamplePath(fixture.document, 3, "missing.wav");
    setSamplePath(fixture.document, 0, "missing.wav");
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() == 0.0F);
    REQUIRE(fixture.errors.size() == 2);
    CHECK(fixture.errors.at(0).channel == 3);
    CHECK(fixture.errors.at(1).channel == 0);
    CHECK(fixture.errors.at(1).message.contains("missing.wav"));
}

TEST_CASE("failed_load_without_an_error_handler_leaves_the_channel_silent")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();
    fixture.manager.setLoadErrorHandler(nullptr);

    setSamplePath(fixture.document, 0, "missing.wav");
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() == 0.0F);
}

TEST_CASE("unchanged_sample_path_does_not_reload")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();
    REQUIRE(fixture.files.opens->load() == 1);

    fixture.document.modify(
        [](beatrix::Project& project)
        { project.channel(0).setMixer({.volumeDb = -3.0F, .pan = 0.0F, .mute = false, .solo = false}); });
    fixture.manager.finishPendingLoads();

    CHECK(fixture.files.opens->load() == 1);
}

TEST_CASE("empty_sample_path_clears_the_sample")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();
    REQUIRE(fixture.firstBlockPeak() > 0.4F * centreGain);

    setSamplePath(fixture.document, 0, "");
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() == 0.0F);
    CHECK(fixture.files.opens->load() == 1);
}

TEST_CASE("stale_load_result_is_dropped")
{
    ManagerFixture fixture;

    // The kick is still loading, or waiting to be applied, when the path is cleared.
    setSamplePath(fixture.document, 0, "kick.wav");
    setSamplePath(fixture.document, 0, "");
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() == 0.0F);
}

TEST_CASE("loads_the_sample_paths_of_the_initial_project")
{
    beatrix::Project project;
    setSamplePath(project, 0, "kick.wav");
    ManagerFixture fixture(project);

    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() > 0.4F * centreGain);
}

TEST_CASE("removed_channel_drops_its_sample")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 7, "kick.wav");
    fixture.manager.finishPendingLoads();

    // Only channel 8 plays; after the remove and add it is a new channel without a sample.
    fixture.document.modify(
        [](beatrix::Project& project)
        {
            project.channel(0).pattern().setStep(0, false);
            project.removeChannel(7);
            project.addChannel();
            project.channel(7).pattern().setStep(0, true);
        });
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() == 0.0F);
    CHECK(fixture.files.opens->load() == 1);
}

TEST_CASE("finish_pending_loads_without_loads_returns")
{
    ManagerFixture fixture;

    fixture.manager.finishPendingLoads();

    CHECK(fixture.files.opens->load() == 0);
}

TEST_CASE("main_component_plays_the_default_kit")
{
    beatrix::MainComponent main;
    FakeAudioDevice device(rate, blockSize);
    main.audioHost().audioDeviceAboutToStart(&device);
    auto project = beatrix::createDefaultProject(juce::File(BEATRIX_KIT_DIR));
    project.channel(0).pattern().setStep(0, true);

    main.document().replace(project);
    main.sampleManager().finishPendingLoads();

    main.audioHost().engine().play();
    juce::AudioBuffer<float> output(2, blockSize);
    main.audioHost().audioDeviceIOCallbackWithContext(nullptr, 0, output.getArrayOfWritePointers(), 2, blockSize, {});
    CHECK(output.getMagnitude(0, 0, blockSize) > 0.1F);
}

TEST_CASE("main_component_logs_a_failed_sample_load")
{
    struct CapturingLogger final : juce::Logger
    {
        void logMessage(const juce::String& message) override
        {
            messages.add(message);
        }
        juce::StringArray messages;
    };
    CapturingLogger logger;
    juce::Logger::setCurrentLogger(&logger);
    {
        beatrix::MainComponent main;
        const auto missing = juce::File(BEATRIX_KIT_DIR).getChildFile("missing.wav").getFullPathName();
        setSamplePath(main.document(), 2, missing);
        main.sampleManager().finishPendingLoads();
    }
    juce::Logger::setCurrentLogger(nullptr);

    REQUIRE(logger.messages.size() == 1);
    CHECK(logger.messages[0].contains("channel 3"));
    CHECK(logger.messages[0].contains("missing.wav"));
}

TEST_CASE("removing_the_last_channel_drops_its_sample")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 7, "kick.wav");
    fixture.manager.finishPendingLoads();

    // The project has seven channels in between, so the eighth has no path at all.
    fixture.document.modify([](beatrix::Project& project) { project.removeChannel(7); });
    fixture.manager.finishPendingLoads();
    fixture.document.modify(
        [](beatrix::Project& project)
        {
            project.channel(0).pattern().setStep(0, false);
            project.addChannel();
            project.channel(7).pattern().setStep(0, true);
        });
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() == 0.0F);
    CHECK(fixture.files.opens->load() == 1);
}

TEST_CASE("rate_change_reloads_every_sample")
{
    ManagerFixture fixture;
    fixture.host.setSampleRateChangeHandler([&fixture](double /*newSampleRate*/) { fixture.manager.reloadAll(); });
    setSamplePath(fixture.document, 0, "kick.wav");
    setSamplePath(fixture.document, 1, "snare.wav");
    fixture.manager.finishPendingLoads();
    REQUIRE(fixture.files.opens->load() == 2);
    REQUIRE(fixture.thirdBlockPeak() == 0.0F);

    FakeAudioDevice faster(96000.0, blockSize);
    fixture.host.audioDeviceAboutToStart(&faster);
    fixture.host.dispatchPendingMessages();
    fixture.manager.finishPendingLoads();

    CHECK(fixture.files.opens->load() == 4);
    CHECK(fixture.thirdBlockPeak() > 0.4F * centreGain);
    CHECK(fixture.errors.empty());
}

TEST_CASE("same_rate_reloads_nothing")
{
    ManagerFixture fixture;
    fixture.host.setSampleRateChangeHandler([&fixture](double /*newSampleRate*/) { fixture.manager.reloadAll(); });
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();

    FakeAudioDevice sameRate(rate, 256);
    fixture.host.audioDeviceAboutToStart(&sameRate);
    fixture.host.dispatchPendingMessages();
    fixture.manager.finishPendingLoads();

    CHECK(fixture.files.opens->load() == 1);
}

TEST_CASE("old_buffer_plays_until_reload_finishes")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();
    fixture.files.files->insert_or_assign("kick.wav", constantWav(0.1F));

    fixture.manager.reloadAll();

    CHECK(fixture.firstBlockPeak() > 0.4F * centreGain); // the reload is not applied before the message loop runs

    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() < 0.2F * centreGain);
    CHECK(fixture.firstBlockPeak() > 0.0F);
    CHECK(fixture.files.opens->load() == 2);
}

TEST_CASE("failed_reload_is_reported")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();
    fixture.files.files->erase("kick.wav");

    fixture.manager.reloadAll();
    fixture.manager.finishPendingLoads();

    CHECK(fixture.firstBlockPeak() == 0.0F);
    REQUIRE(fixture.errors.size() == 1);
    CHECK(fixture.errors.at(0).channel == 0);
    CHECK(fixture.errors.at(0).message.contains("kick.wav"));
}

TEST_CASE("reload_all_skips_channels_without_a_sample")
{
    ManagerFixture fixture;

    fixture.manager.reloadAll();
    fixture.manager.finishPendingLoads();

    CHECK(fixture.files.opens->load() == 0);
    CHECK(fixture.errors.empty());
}

TEST_CASE("load_result_at_an_old_rate_is_dropped")
{
    ManagerFixture fixture;
    setSamplePath(fixture.document, 0, "kick.wav");
    fixture.manager.finishPendingLoads();
    fixture.files.files->insert_or_assign("kick.wav", constantWav(0.1F));

    // The reload runs at 44.1 kHz, but the device restarts at 96 kHz before its result is applied.
    fixture.manager.reloadAll();
    FakeAudioDevice faster(96000.0, blockSize);
    fixture.host.audioDeviceAboutToStart(&faster);
    fixture.manager.finishPendingLoads();

    CHECK(fixture.files.opens->load() == 2);
    CHECK(fixture.firstBlockPeak() > 0.4F * centreGain);
}

TEST_CASE("main_component_reloads_samples_when_the_rate_changes")
{
    struct CapturingLogger final : juce::Logger
    {
        void logMessage(const juce::String& message) override
        {
            messages.add(message);
        }
        juce::StringArray messages;
    };
    CapturingLogger logger;
    juce::Logger::setCurrentLogger(&logger);
    {
        beatrix::MainComponent main;
        FakeAudioDevice device(rate, blockSize);
        main.audioHost().audioDeviceAboutToStart(&device);
        main.audioHost().dispatchPendingMessages();
        const auto missing = juce::File(BEATRIX_KIT_DIR).getChildFile("missing.wav").getFullPathName();
        setSamplePath(main.document(), 2, missing);
        main.sampleManager().finishPendingLoads();
        REQUIRE(logger.messages.size() == 1);

        FakeAudioDevice faster(96000.0, blockSize);
        main.audioHost().audioDeviceAboutToStart(&faster);
        main.audioHost().dispatchPendingMessages();
        main.sampleManager().finishPendingLoads();
    }
    juce::Logger::setCurrentLogger(nullptr);

    // The failed load is tried again at the new rate, so the error is logged twice.
    REQUIRE(logger.messages.size() == 2);
    CHECK(logger.messages.getReference(1).contains("channel 3"));
}
