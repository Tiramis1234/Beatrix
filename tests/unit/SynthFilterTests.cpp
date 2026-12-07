#include <beatrix/engine/SynthInstrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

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

// A synth that plays a sine of A4 through a filter at 1 kHz with the highest resonance, so the filter keeps a lot of
// state, and with a flat envelope that ends right at noteOff.
beatrix::SynthInstrument resonantSynth()
{
    beatrix::SynthInstrument synth;
    synth.prepare(sampleRate, length);
    synth.update(synthChannel(a4, {.cutoffHz = 1000.0F, .resonance = 1.0F}));
    return synth;
}

// Renders the next count samples into a fresh buffer and returns the left channel.
std::vector<float> renderNext(beatrix::SynthInstrument& synth, int count)
{
    juce::AudioBuffer<float> buffer(2, count);
    buffer.clear();
    synth.render(buffer, 0, count);
    std::vector<float> values;
    values.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i)
    {
        values.push_back(buffer.getSample(0, i));
    }
    return values;
}

// The biggest difference between neighbouring samples in [start, end).
float biggestStep(const std::vector<float>& values, int start, int end)
{
    float biggest = 0.0F;
    for (auto i = static_cast<std::size_t>(start); i < static_cast<std::size_t>(end); ++i)
    {
        biggest = std::max(biggest, std::abs(values.at(i) - values.at(i - 1)));
    }
    return biggest;
}

std::vector<float> tail(const std::vector<float>& values, int from)
{
    return {values.begin() + from, values.end()};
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

TEST_CASE("retrigger_with_the_filter_declicks_without_jumps")
{
    // The settled tone is retriggered at sample 2025, near its peak. The note that fades out keeps its own filter, so
    // it goes on smoothly next to the new note, whose filter starts from silence.
    auto synth = resonantSynth();
    synth.noteOn();
    auto values = renderNext(synth, 2025);
    synth.noteOn();
    const auto after = renderNext(synth, 2375);
    values.insert(values.end(), after.begin(), after.end());

    // The new note alone rings at the 1 kHz of the resonance while its filter settles.
    auto fresh = resonantSynth();
    fresh.noteOn();
    const auto newNote = renderNext(fresh, 500);

    // Around the retrigger no step is bigger than a step of the settled tone, at most 1.24 * 2 pi / 100, plus a step
    // of the new note. Without its own filter the old note would jump by about 1.
    CHECK(biggestStep(values, 1900, 2400) < biggestStep(values, 4000, 4400) + biggestStep(newNote, 1, 500));
}

TEST_CASE("every_note_starts_with_a_fresh_filter")
{
    // After the first note, a new note sounds exactly like the first note of a fresh synth: nothing of the filter
    // state of the earlier note is left.
    auto fresh = resonantSynth();
    fresh.noteOn();
    const auto expected = renderNext(fresh, 1000);

    auto synth = resonantSynth();
    synth.noteOn();
    static_cast<void>(renderNext(synth, 2025));

    SECTION("after_silence")
    {
        synth.noteOff();
        static_cast<void>(renderNext(synth, 100));
        synth.noteOn();

        CHECK(renderNext(synth, 1000) == expected);
    }

    SECTION("on_a_retrigger_once_the_old_note_has_faded_out")
    {
        synth.noteOn();

        // The old note fades out over 220 samples.
        CHECK(tail(renderNext(synth, 1000), 300) == tail(expected, 300));
    }

    SECTION("on_every_later_retrigger_once_the_old_note_has_faded_out")
    {
        // The two filters swap roles on every retrigger, so the third note gets the first note's filter back.
        synth.noteOn();
        static_cast<void>(renderNext(synth, 1000));
        synth.noteOn();

        CHECK(tail(renderNext(synth, 1000), 300) == tail(expected, 300));
    }
}
