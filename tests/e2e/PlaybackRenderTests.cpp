#include <beatrix/engine/Engine.h>
#include <beatrix/engine/InstrumentFactory.h>
#include <beatrix/engine/SamplerInstrument.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <memory>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int stepSamples = 6000; // 120 BPM at 48 kHz: a 1/16 step
constexpr int renderSamples = stepSamples * 4 + 1;
constexpr float channel0Level = 0.5F;
constexpr float channel1Level = 0.25F;
// A channel at the centre gets cos(pi / 4) in both channels: the constant-power pan law, about -3 dB.
const float centreGain = std::cos(juce::MathConstants<float>::pi / 4.0F);

std::shared_ptr<const juce::AudioBuffer<float>> impulse(float level)
{
    auto buffer = std::make_shared<juce::AudioBuffer<float>>(2, 1);
    buffer->setSample(0, 0, level);
    buffer->setSample(1, 0, level);
    return buffer;
}

void loadSampler(beatrix::Engine& engine, int channel, const beatrix::Channel& source,
                 std::shared_ptr<const juce::AudioBuffer<float>> sample)
{
    auto instrument = beatrix::createInstrument(source);
    auto* sampler = dynamic_cast<beatrix::SamplerInstrument*>(instrument.get());
    REQUIRE(sampler != nullptr);
    sampler->setSample(std::move(sample));
    engine.setInstrument(channel, std::move(instrument));
}

bool sampleEquals(const juce::AudioBuffer<float>& buffer, int sample, float level)
{
    return buffer.getSample(0, sample) == level && buffer.getSample(1, sample) == level;
}
} // namespace

TEST_CASE("known_pattern_renders_samples_at_step_positions")
{
    beatrix::Project project;
    project.channel(0).pattern().setStep(0, true);
    project.channel(1).pattern().setStep(4, true);

    beatrix::Engine engine;
    engine.prepare(sampleRate, renderSamples);
    engine.setProject(project);
    loadSampler(engine, 0, project.channel(0), impulse(channel0Level));
    loadSampler(engine, 1, project.channel(1), impulse(channel1Level));
    engine.play();

    juce::AudioBuffer<float> buffer(2, renderSamples);
    engine.render(buffer, renderSamples);

    CHECK(sampleEquals(buffer, 0, centreGain * channel0Level));
    CHECK(sampleEquals(buffer, stepSamples * 4, centreGain * channel1Level));
    CHECK(sampleEquals(buffer, 1, 0.0F));
    CHECK(sampleEquals(buffer, stepSamples * 4 - 1, 0.0F));
}