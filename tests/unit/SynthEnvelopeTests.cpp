#include <beatrix/engine/SynthInstrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_vector.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cstddef>
#include <vector>

namespace
{
using Samples = std::vector<float>;

// At 44 kHz, A4 (MIDI 69, 440 Hz) has a period of exactly 100 samples, and 10 ms are 440 samples. A sine that starts
// at phase 0 peaks at +1 on samples 25, 125, 225, ..., so those samples show the envelope itself.
constexpr double sampleRate = 44000.0;
constexpr int a4 = 69;
constexpr int blockSize = 100;
constexpr int tenMs = 440;

// The envelope moves by one step per sample, so a check may be off by one step: 1 / 440 for 10 ms.
constexpr float stepMargin = 0.005F;

struct Envelope
{
    float attackMs;
    float decayMs;
    float sustain;
    float releaseMs;
};

beatrix::Channel synthChannel(const Envelope& envelope)
{
    beatrix::SynthParams params;
    params.waveform = beatrix::Waveform::sine;
    params.note = a4;
    params.attackMs = envelope.attackMs;
    params.decayMs = envelope.decayMs;
    params.sustain = envelope.sustain;
    params.releaseMs = envelope.releaseMs;
    beatrix::Channel channel;
    channel.setInstrument(beatrix::InstrumentType::synth);
    channel.setSynth(params);
    return channel;
}

// Plays like the engine does: update() at the start of every block of 100 samples, noteOff (when given) at the
// start of the block that begins at noteOffAt. Returns the left channel.
Samples play(const Envelope& envelope, int length, int noteOffAt = -1, double rate = sampleRate)
{
    beatrix::SynthInstrument synth;
    synth.prepare(rate, blockSize);
    const beatrix::Channel channel = synthChannel(envelope);
    juce::AudioBuffer<float> buffer(2, length);
    buffer.clear();
    for (int start = 0; start < length; start += blockSize)
    {
        synth.update(channel);
        if (start == 0)
        {
            synth.noteOn();
        }
        if (start == noteOffAt)
        {
            synth.noteOff();
        }
        synth.render(buffer, start, blockSize);
    }

    Samples values;
    for (int i = 0; i < length; ++i)
    {
        values.push_back(buffer.getSample(0, i));
    }
    return values;
}

// The samples first, first + 100, ... up to before end: the peaks of the sine when first is 25.
Samples every100th(const Samples& values, int first, int end)
{
    Samples picked;
    for (int i = first; i < end; i += 100)
    {
        picked.push_back(values.at(static_cast<std::size_t>(i)));
    }
    return picked;
}

// The expected envelope at the given samples, a straight line from `from` (at sample 0) to `to` (at sample length).
Samples line(float from, float to, int length, const std::vector<int>& at)
{
    Samples values;
    for (const int i : at)
    {
        values.push_back(from + ((to - from) * static_cast<float>(i) / static_cast<float>(length)));
    }
    return values;
}

bool allZero(const Samples& values, int start)
{
    for (std::size_t i = static_cast<std::size_t>(start); i < values.size(); ++i)
    {
        if (values.at(i) != 0.0F)
        {
            return false;
        }
    }
    return true;
}
} // namespace

TEST_CASE("attack_rises_to_full_level_in_attack_time")
{
    const auto values = play({.attackMs = 10.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 0.0F}, 1000);

    // A straight rise from 0 to 1 over 440 samples, then the full level.
    CHECK_THAT(every100th(values, 25, tenMs),
               Catch::Matchers::Approx(line(0.0F, 1.0F, tenMs, {25, 125, 225, 325, 425})).margin(stepMargin));
    CHECK_THAT(every100th(values, 525, 1000), Catch::Matchers::Approx(Samples{1.0F, 1.0F, 1.0F, 1.0F, 1.0F}));

    // At twice the sample rate the period is 200 samples and 10 ms are 880 samples, so the peak at sample 450 is
    // about halfway up the attack.
    const auto doubled =
        play({.attackMs = 10.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 0.0F}, 500, -1, 2.0 * sampleRate);
    CHECK_THAT(Samples{doubled.at(450)}, Catch::Matchers::Approx(Samples{450.0F / 880.0F}).margin(stepMargin));
}

TEST_CASE("decay_falls_to_sustain_level")
{
    const auto values = play({.attackMs = 0.0F, .decayMs = 10.0F, .sustain = 0.5F, .releaseMs = 0.0F}, 1000);

    // From the full level straight down to the sustain level over 440 samples, then the sustain level.
    CHECK_THAT(every100th(values, 25, tenMs),
               Catch::Matchers::Approx(line(1.0F, 0.5F, tenMs, {25, 125, 225, 325, 425})).margin(stepMargin));
    CHECK_THAT(every100th(values, 525, 1000), Catch::Matchers::Approx(Samples{0.5F, 0.5F, 0.5F, 0.5F, 0.5F}));
}

TEST_CASE("release_falls_to_silence_after_note_off")
{
    SECTION("from_the_sustain_level")
    {
        const auto values = play({.attackMs = 0.0F, .decayMs = 0.0F, .sustain = 0.8F, .releaseMs = 10.0F}, 1000, 200);

        // The sustain level until noteOff at sample 200, then straight down to 0 over 440 samples, then silence.
        CHECK_THAT(every100th(values, 25, 200), Catch::Matchers::Approx(Samples{0.8F, 0.8F}));
        CHECK_THAT(every100th(values, 225, 200 + tenMs),
                   Catch::Matchers::Approx(line(0.8F, 0.0F, tenMs, {25, 125, 225, 325, 425})).margin(stepMargin));
        CHECK(allZero(values, 200 + tenMs + 1));
    }

    SECTION("from_an_unfinished_decay_while_the_parameters_are_sent_every_block")
    {
        // A decay of 1000 samples to sustain 0 is at 0.9 when noteOff comes at sample 100; the release from there
        // still takes 10 ms.
        const auto values =
            play({.attackMs = 0.0F, .decayMs = 1000.0F / 44.0F, .sustain = 0.0F, .releaseMs = 10.0F}, 1000, 100);

        const float atNoteOff = 0.9F;
        CHECK_THAT(every100th(values, 125, 100 + tenMs),
                   Catch::Matchers::Approx(line(atNoteOff, 0.0F, tenMs, {25, 125, 225, 325, 425})).margin(stepMargin));
        CHECK(allZero(values, 100 + tenMs + 1));
    }
}

TEST_CASE("synth_reset_silences_the_release_tail")
{
    beatrix::SynthInstrument synth;
    synth.prepare(sampleRate, blockSize);
    synth.update(synthChannel({.attackMs = 0.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 10.0F}));
    synth.noteOn();
    juce::AudioBuffer<float> buffer(2, blockSize);
    buffer.clear();
    synth.render(buffer, 0, blockSize);
    synth.noteOff(); // a release of 440 samples begins

    synth.reset();
    buffer.clear();
    synth.render(buffer, 0, blockSize);

    CHECK(buffer.getMagnitude(0, blockSize) == 0.0F);
}
