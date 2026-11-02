#include <beatrix/engine/Engine.h>
#include <beatrix/engine/EngineBridge.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>
#include <memory>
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
