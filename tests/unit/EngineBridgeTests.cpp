#include <beatrix/engine/Engine.h>
#include <beatrix/engine/EngineBridge.h>
#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#include "support/FakeInstrument.h"

namespace
{
using beatrix::test::FakeInstrument;

FakeInstrument& addFake(beatrix::Engine& engine, int channel)
{
    auto fake = std::make_unique<FakeInstrument>();
    FakeInstrument& reference = *fake;
    engine.setInstrument(channel, std::move(fake));
    return reference;
}

void renderBlock(beatrix::Engine& engine)
{
    juce::AudioBuffer<float> buffer(2, 512);
    engine.render(buffer, 512);
}

// Renders one block on a thread of its own, the way the audio device does.
void renderOnAudioThread(beatrix::Engine& engine)
{
    std::thread([&engine] { renderBlock(engine); }).join();
}

// Remembers the thread it is destroyed on.
class ThreadRecordingInstrument final : public beatrix::Instrument
{
public:
    explicit ThreadRecordingInstrument(std::optional<std::thread::id>& destroyedOnThread)
        : destroyedOn(destroyedOnThread)
    {
    }

    ThreadRecordingInstrument(const ThreadRecordingInstrument&) = delete;
    ThreadRecordingInstrument(ThreadRecordingInstrument&&) = delete;
    ThreadRecordingInstrument& operator=(const ThreadRecordingInstrument&) = delete;
    ThreadRecordingInstrument& operator=(ThreadRecordingInstrument&&) = delete;

    ~ThreadRecordingInstrument() override
    {
        destroyedOn = std::this_thread::get_id();
    }

    void prepare(double /*sampleRate*/, int /*maximumBlockSize*/) override
    {
    }

    void update(const beatrix::Channel& /*channel*/) override
    {
    }

    void noteOn() override
    {
    }

    void noteOff() override
    {
    }

    void reset() override
    {
    }

    void render(juce::AudioBuffer<float>& /*buffer*/, int /*startSample*/, int /*numSamples*/) override
    {
    }

private:
    std::optional<std::thread::id>& destroyedOn;
};

void setStep(beatrix::ProjectDocument& document, int step, bool on)
{
    document.modify([step, on](beatrix::Project& project) { project.channel(0).pattern().setStep(step, on); });
}
} // namespace

TEST_CASE("bridge_publishes_project_changes_to_the_engine")
{
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    FakeInstrument& fake = addFake(engine, 0);
    beatrix::ProjectDocument document;
    setStep(document, 0, true);

    SECTION("the_current_project_at_once")
    {
        const beatrix::EngineBridge bridge(document, engine);
        engine.play();
        renderBlock(engine);

        CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{0});
    }

    SECTION("every_change_after_that")
    {
        const beatrix::EngineBridge bridge(document, engine);
        setStep(document, 0, false);
        engine.play();
        renderBlock(engine);

        CHECK(fake.notes.empty());
        REQUIRE(fake.updates.size() == 1);
        CHECK_FALSE(fake.updates.front().pattern().isStepOn(0));
    }

    SECTION("nothing_after_the_bridge_is_gone")
    {
        {
            const beatrix::EngineBridge bridge(document, engine);
        }
        setStep(document, 0, false);
        engine.play();
        renderBlock(engine);

        CHECK(fake.noteOnSamples() == std::vector<std::int64_t>{0});
    }
}

TEST_CASE("replaced_sample_is_released_on_the_message_thread")
{
    // Until #58 a sample lives in its instrument, so replacing the instrument stands for replacing the sample.
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    beatrix::ProjectDocument document;
    const beatrix::EngineBridge bridge(document, engine);
    std::optional<std::thread::id> destroyedOn;
    engine.setInstrument(0, std::make_unique<ThreadRecordingInstrument>(destroyedOn));
    engine.play();
    renderOnAudioThread(engine); // the audio thread now plays it

    addFake(engine, 0);
    CHECK_FALSE(destroyedOn.has_value()); // the audio thread may be rendering it right now

    renderOnAudioThread(engine);
    CHECK_FALSE(destroyedOn.has_value()); // the audio thread moved on to the new one but did not free the old one

    // The next change on the message thread frees it there (destroyedOn stays empty if it is not freed).
    setStep(document, 0, true);
    CHECK(destroyedOn == std::this_thread::get_id());
}
