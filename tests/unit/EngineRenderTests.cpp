#include <beatrix/engine/Engine.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <memory>
#include <utility>

#include "support/FakeInstrument.h"

namespace
{
using beatrix::test::FakeInstrument;

// Gives the engine a fake instrument for the channel and returns it so the test can look at what it recorded.
FakeInstrument& addFake(beatrix::Engine& engine, int channel, float level = 0.0F)
{
    auto fake = std::make_unique<FakeInstrument>(level);
    FakeInstrument& reference = *fake;
    engine.setInstrument(channel, std::move(fake));
    return reference;
}

void fill(juce::AudioBuffer<float>& buffer, float value)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        juce::FloatVectorOperations::fill(buffer.getWritePointer(channel), value, buffer.getNumSamples());
    }
}

// True when both channels hold exactly value in [start, end).
bool hasLevel(const juce::AudioBuffer<float>& buffer, int start, int end, float value)
{
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = start; i < end; ++i)
        {
            if (buffer.getSample(channel, i) != value)
            {
                return false;
            }
        }
    }
    return true;
}
} // namespace

TEST_CASE("stopped_engine_renders_silence")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    beatrix::Engine engine;
    engine.prepare(48000.0, 512);
    engine.setProject(project);
    FakeInstrument& fake = addFake(engine, 0, 0.5F);

    juce::AudioBuffer<float> buffer(2, 512);
    fill(buffer, 0.25F);

    engine.render(buffer, 512);

    CHECK(hasLevel(buffer, 0, 512, 0.0F));
    CHECK(fake.calls.empty());
    CHECK_FALSE(engine.isPlaying());
    CHECK(engine.playheadStep() == -1);
}

TEST_CASE("play_and_stop_change_is_playing")
{
    beatrix::Engine engine;
    CHECK_FALSE(engine.isPlaying());

    engine.stop();
    CHECK_FALSE(engine.isPlaying());

    engine.play();
    CHECK(engine.isPlaying());

    engine.play();
    CHECK(engine.isPlaying());

    engine.stop();
    CHECK_FALSE(engine.isPlaying());
}
