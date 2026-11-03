#include <beatrix/engine/Engine.h>
#include <beatrix/gui/EngineTransport.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

namespace
{
// Renders the engine the way the audio device does, in blocks of 512 samples.
void renderSamples(beatrix::Engine& engine, int numSamples)
{
    juce::AudioBuffer<float> buffer(2, 512);
    for (int done = 0; done < numSamples; done += 512)
    {
        engine.render(buffer, 512);
    }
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
