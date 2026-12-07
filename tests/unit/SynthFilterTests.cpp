#include <beatrix/engine/SynthInstrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <numbers>

namespace
{
// At 44 kHz, A4 (MIDI 69, 440 Hz) has a period of exactly 100 samples.
constexpr double sampleRate = 44000.0;
constexpr int a4 = 69;
constexpr int a7 = a4 + 36;  // 3520 Hz, three octaves up
constexpr int length = 8800; // 200 ms: the filter has long settled in the second half

struct Filter
{
    float cutoffHz;
    float resonance;
};

beatrix::Channel synthChannel(int note, const Filter& filter)
{
    beatrix::SynthParams params;
    params.waveform = beatrix::Waveform::sine;
    params.note = note;
    params.attackMs = 0.0F; // a flat envelope, so only the filter shapes the level
    params.decayMs = 0.0F;
    params.sustain = 1.0F;
    params.releaseMs = 0.0F;
    params.cutoffHz = filter.cutoffHz;
    params.resonance = filter.resonance;
    beatrix::Channel channel;
    channel.setInstrument(beatrix::InstrumentType::synth);
    channel.setSynth(params);
    return channel;
}

// Plays a sine of the given note through the filter for 200 ms and returns the left channel.
juce::AudioBuffer<float> play(int note, const Filter& filter, double rate = sampleRate)
{
    beatrix::SynthInstrument synth;
    synth.prepare(rate, length);
    synth.update(synthChannel(note, filter));
    synth.noteOn();
    juce::AudioBuffer<float> buffer(2, length);
    buffer.clear();
    synth.render(buffer, 0, length);
    return buffer;
}

// The peak level once the filter has settled: the biggest sample of the second half.
float settledLevel(int note, const Filter& filter, double rate = sampleRate)
{
    return play(note, filter, rate).getMagnitude(0, length / 2, length / 2);
}
} // namespace

TEST_CASE("low_pass_attenuates_above_cutoff")
{
    const Filter at1kHz{.cutoffHz = 1000.0F, .resonance = 0.0F};

    // Without resonance the filter is a two-pole Butterworth low-pass: 440 Hz, below the cutoff, passes almost
    // unchanged, and 3520 Hz, almost two octaves above it, keeps less than a tenth of its level.
    CHECK(settledLevel(a4, at1kHz) > 0.95F);
    CHECK(settledLevel(a7, at1kHz) < 0.1F);
    // With the cutoff at 10 kHz, 3520 Hz passes.
    CHECK(settledLevel(a7, {.cutoffHz = 10000.0F, .resonance = 0.0F}) > 0.95F);
}

TEST_CASE("a_cutoff_of_20_khz_leaves_the_tone_unfiltered")
{
    // The highest cutoff opens the filter: the output is the plain sine, sample for sample.
    const auto buffer = play(a7, {.cutoffHz = 20000.0F, .resonance = 1.0F});

    for (int i = 0; i < length; ++i)
    {
        const double expected = std::sin(2.0 * std::numbers::pi * 3520.0 * i / sampleRate);
        CHECK_THAT(buffer.getSample(0, i), Catch::Matchers::WithinAbs(expected, 1.0e-4));
    }
}

TEST_CASE("resonance_boosts_near_cutoff")
{
    // At the cutoff the level is the Q of the filter. Resonance 0 gives Q = 1 / sqrt 2 (3 dB down), resonance 1 gives
    // Q = 10 and Q grows exponentially in between, so resonance 0.5 gives sqrt(10 / sqrt 2) / sqrt 2.
    const float sqrtHalf = std::sqrt(0.5F);
    CHECK_THAT(settledLevel(a4, {.cutoffHz = 440.0F, .resonance = 0.0F}), Catch::Matchers::WithinRel(sqrtHalf, 0.01F));
    CHECK_THAT(settledLevel(a4, {.cutoffHz = 440.0F, .resonance = 0.5F}),
               Catch::Matchers::WithinRel(sqrtHalf * std::sqrt(10.0F / sqrtHalf), 0.01F));
    CHECK_THAT(settledLevel(a4, {.cutoffHz = 440.0F, .resonance = 1.0F}), Catch::Matchers::WithinRel(10.0F, 0.01F));
}

TEST_CASE("cutoff_stays_below_half_the_sample_rate")
{
    // At 32 kHz a cutoff of 19 kHz is above the highest frequency the filter can represent, so it is held just below
    // 16 kHz: 440 Hz passes unchanged instead of the filter going unstable.
    CHECK_THAT(settledLevel(a4, {.cutoffHz = 19000.0F, .resonance = 0.0F}, 32000.0),
               Catch::Matchers::WithinAbs(1.0, 0.01));
}

TEST_CASE("filter_follows_the_prepared_sample_rate")
{
    // At 88 kHz the cutoff is still 440 Hz: a 440 Hz tone comes out 3 dB down, as at 44 kHz.
    CHECK_THAT(settledLevel(a4, {.cutoffHz = 440.0F, .resonance = 0.0F}, 2.0 * sampleRate),
               Catch::Matchers::WithinRel(std::sqrt(0.5F), 0.01F));
}
