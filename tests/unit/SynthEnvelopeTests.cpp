#include <beatrix/engine/SynthInstrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_vector.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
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
constexpr float margin = 1.0e-5F;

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
    params.cutoffHz = 20000.0F; // the filter is open, so the sine shows the envelope alone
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

// The biggest difference between neighbouring samples in [start, end).
float biggestStep(const Samples& values, int start, int end)
{
    float biggest = 0.0F;
    for (auto i = static_cast<std::size_t>(start); i < static_cast<std::size_t>(end); ++i)
    {
        biggest = std::max(biggest, std::abs(values.at(i) - values.at(i - 1)));
    }
    return biggest;
}

bool allZero(const Samples& values, int start)
{
    for (auto i = static_cast<std::size_t>(start); i < values.size(); ++i)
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

    SECTION("during_the_release")
    {
        synth.noteOff(); // a release of 440 samples begins
        synth.reset();
        buffer.clear();
        synth.render(buffer, 0, blockSize);

        CHECK(buffer.getMagnitude(0, blockSize) == 0.0F);
    }

    SECTION("while_a_retriggered_note_fades_out")
    {
        synth.noteOn();
        synth.render(buffer, 0, 10); // 10 of the 220 samples of the fade
        synth.reset();
        buffer.clear();
        synth.render(buffer, 0, blockSize);

        CHECK(buffer.getMagnitude(0, blockSize) == 0.0F);
    }

    SECTION("so_the_next_note_starts_from_silence")
    {
        synth.reset();
        synth.noteOn();
        buffer.clear();
        synth.render(buffer, 0, blockSize);

        // Nothing of the reset note fades out next to the new one.
        beatrix::SynthInstrument fresh;
        fresh.prepare(sampleRate, blockSize);
        fresh.update(synthChannel({.attackMs = 0.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 10.0F}));
        fresh.noteOn();
        juce::AudioBuffer<float> expected(2, blockSize);
        expected.clear();
        fresh.render(expected, 0, blockSize);
        for (int i = 0; i < blockSize; ++i)
        {
            CHECK(buffer.getSample(0, i) == expected.getSample(0, i));
        }
    }
}

TEST_CASE("retrigger_declicks_without_jumps")
{
    // A note at full level is retriggered right before sample 125, the peak of its sine. Without a declick the output
    // would jump from 1 to the silent start of the new note. With it, the old note fades out over 5 ms (220 samples)
    // while the new one rises through its 5 ms attack from phase 0.
    beatrix::SynthInstrument synth;
    synth.prepare(sampleRate, blockSize);
    synth.update(synthChannel({.attackMs = 5.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 0.0F}));
    synth.noteOn();
    juce::AudioBuffer<float> buffer(2, 800);
    buffer.clear();
    synth.render(buffer, 0, 125);

    SECTION("once")
    {
        synth.noteOn();
    }
    SECTION("twice_on_the_same_sample")
    {
        // A preview and a step of the pattern can start on the same sample: the note that sounds still fades out.
        synth.noteOn();
        synth.noteOn();
    }
    synth.render(buffer, 125, 675);

    Samples values;
    for (int i = 0; i < 800; ++i)
    {
        values.push_back(buffer.getSample(0, i));
    }

    // Around the retrigger no step between neighbouring samples is much bigger than the steps of the plain tone
    // after the fade, at most 2 pi / 100.
    CHECK(biggestStep(values, 100, 500) < biggestStep(values, 500, 800) + 0.02F);
    // The new note restarted its envelope and its phase: 25 samples in, the old note is at a zero of its sine and the
    // new one at its first peak, 26 / 220 of the way up its attack.
    CHECK_THAT(Samples{values.at(125 + 25)}, Catch::Matchers::Approx(Samples{26.0F / 220.0F}).margin(margin));
    // After 5 ms only the new note is left, at full level.
    CHECK_THAT(every100th(values, 125 + 225, 800), Catch::Matchers::Approx(Samples{1.0F, 1.0F, 1.0F, 1.0F, 1.0F}));
}

TEST_CASE("declick_lasts_5_ms_at_the_prepared_sample_rate")
{
    // At 88 kHz the fade takes 440 samples: 300 samples after the retrigger the old note still sounds next to the new
    // one, and 450 samples after it only the new note is left.
    const Envelope flat{.attackMs = 0.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 0.0F};
    const double doubleRate = 2.0 * sampleRate;
    juce::AudioBuffer<float> retriggered(2, 500);
    juce::AudioBuffer<float> single(2, 500);
    retriggered.clear();
    single.clear();

    beatrix::SynthInstrument synth;
    synth.prepare(doubleRate, 500);
    synth.update(synthChannel(flat));
    synth.noteOn();
    synth.render(retriggered, 0, 50); // the old note is at its peak
    retriggered.clear();
    synth.noteOn();
    synth.render(retriggered, 0, 500);

    beatrix::SynthInstrument fresh;
    fresh.prepare(doubleRate, 500);
    fresh.update(synthChannel(flat));
    fresh.noteOn();
    fresh.render(single, 0, 500);

    CHECK(std::abs(retriggered.getSample(0, 300) - single.getSample(0, 300)) > 0.1F);
    // From sample 440 on nothing of the old note is left, not even on the first sample after the fade.
    for (int i = 440; i < 500; ++i)
    {
        CHECK(retriggered.getSample(0, i) == single.getSample(0, i));
    }
}

TEST_CASE("the_fade_goes_on_after_the_new_note_ends")
{
    // The new note ends right away (release 0), so its envelope is idle, but the old note still fades out over 5 ms
    // (220 samples) and then the synth is silent.
    beatrix::SynthInstrument synth;
    synth.prepare(sampleRate, blockSize);
    synth.update(synthChannel({.attackMs = 0.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 0.0F}));
    synth.noteOn();
    juce::AudioBuffer<float> buffer(2, 400);
    buffer.clear();
    synth.render(buffer, 0, 125);
    buffer.clear();
    synth.noteOn();
    synth.noteOff();
    synth.render(buffer, 0, 400);

    CHECK(buffer.getMagnitude(0, 0, 100) > 0.5F);
    CHECK(buffer.getMagnitude(0, 220, 180) == 0.0F);
}
