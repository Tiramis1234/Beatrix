#include <beatrix/engine/SynthInstrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_vector.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <vector>

namespace
{
using Samples = std::vector<float>;

constexpr float margin = 1.0e-5F;

// At 44 kHz, A4 (MIDI 69, 440 Hz) has a period of exactly 100 samples.
constexpr double periodOf100 = 44000.0;
constexpr int a4 = 69;

juce::AudioBuffer<float> outputBuffer(int length)
{
    juce::AudioBuffer<float> buffer(2, length);
    buffer.clear();
    return buffer;
}

Samples read(const juce::AudioBuffer<float>& buffer, int channel, int start, int count)
{
    Samples values;
    for (int i = start; i < start + count; ++i)
    {
        values.push_back(buffer.getSample(channel, i));
    }
    return values;
}

// A flat envelope (full level from the first sample, silent right after noteOff) and an open filter, so these tests
// see the plain oscillator. The envelope and the filter have their own tests in SynthEnvelopeTests.cpp and
// SynthFilterTests.cpp.
void setParams(beatrix::SynthInstrument& synth, beatrix::Waveform waveform, int note, float gainDb = 0.0F)
{
    beatrix::SynthParams params;
    params.attackMs = 0.0F;
    params.decayMs = 0.0F;
    params.sustain = 1.0F;
    params.releaseMs = 0.0F;
    params.cutoffHz = 20000.0F;
    params.waveform = waveform;
    params.note = note;
    params.gainDb = gainDb;
    beatrix::Channel channel;
    channel.setInstrument(beatrix::InstrumentType::synth);
    channel.setSynth(params);
    synth.update(channel);
}

beatrix::SynthInstrument makeSynth(double sampleRate, beatrix::Waveform waveform, int note, float gainDb = 0.0F)
{
    beatrix::SynthInstrument synth;
    synth.prepare(sampleRate, 512);
    setParams(synth, waveform, note, gainDb);
    return synth;
}

// Renders the next count samples into a fresh buffer and returns the left channel.
Samples renderNext(beatrix::SynthInstrument& synth, int count)
{
    auto buffer = outputBuffer(count);
    synth.render(buffer, 0, count);
    return read(buffer, 0, 0, count);
}

// The expected wave for the samples first .. first + count - 1, one cycle every 100 samples.
Samples expectedWave(int first, int count, const std::function<double(double)>& wave)
{
    Samples values;
    for (int n = first; n < first + count; ++n)
    {
        values.push_back(static_cast<float>(wave(static_cast<double>(n % 100) / 100.0)));
    }
    return values;
}

double sine(double phase)
{
    return std::sin(2.0 * std::numbers::pi * phase);
}

double triangle(double phase)
{
    return 1.0 - (4.0 * std::abs(std::fmod(phase + 0.25, 1.0) - 0.5));
}

// At 100 samples per cycle the jumps of saw and square fall on whole samples, so only the sample on a jump is
// corrected: it is the midpoint of the jump, 0. Every other sample is the plain wave.
double gridSaw(double phase)
{
    return phase == 0.0 ? 0.0 : (2.0 * phase) - 1.0;
}

double gridSquare(double phase)
{
    if (phase == 0.0 || phase == 0.5)
    {
        return 0.0;
    }
    return phase < 0.5 ? 1.0 : -1.0;
}

int risingZeroCrossings(const Samples& values)
{
    int count = 0;
    for (std::size_t i = 1; i < values.size(); ++i)
    {
        if (values.at(i - 1) < 0.0F && values.at(i) >= 0.0F)
        {
            ++count;
        }
    }
    return count;
}

Samples zeros(int count)
{
    Samples values(static_cast<std::size_t>(count), 0.0F); // not braces: they would make a 2-element list
    return values;
}
} // namespace

TEST_CASE("c3_renders_at_130_8_hz")
{
    // Over 10 s, 130.81 Hz has 1308 rising zero crossings after the start and 261.63 Hz (C4) has 2616.
    auto c3 = makeSynth(48000.0, beatrix::Waveform::sine, 48);
    c3.noteOn();
    CHECK(risingZeroCrossings(renderNext(c3, 480000)) == 1308);

    auto c4 = makeSynth(48000.0, beatrix::Waveform::sine, 60);
    c4.noteOn();
    CHECK(risingZeroCrossings(renderNext(c4, 480000)) == 2616);
}

TEST_CASE("a4_renders_at_440_hz")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);
    synth.noteOn();

    const auto values = renderNext(synth, 100);

    CHECK_THAT(Samples({values.at(25), values.at(75)}), Catch::Matchers::Approx(Samples{1.0F, -1.0F}).margin(margin));
}

TEST_CASE("sine_has_the_expected_shape")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);
    synth.noteOn();
    auto buffer = outputBuffer(200);

    synth.render(buffer, 0, 200);

    CHECK_THAT(read(buffer, 0, 0, 200), Catch::Matchers::Approx(expectedWave(0, 200, sine)).margin(margin));
    CHECK_THAT(read(buffer, 1, 0, 200), Catch::Matchers::Approx(expectedWave(0, 200, sine)).margin(margin));
}

TEST_CASE("saw_square_and_triangle_have_the_expected_shape")
{
    auto sawSynth = makeSynth(periodOf100, beatrix::Waveform::saw, a4);
    sawSynth.noteOn();
    CHECK_THAT(renderNext(sawSynth, 200), Catch::Matchers::Approx(expectedWave(0, 200, gridSaw)).margin(margin));

    auto squareSynth = makeSynth(periodOf100, beatrix::Waveform::square, a4);
    squareSynth.noteOn();
    CHECK_THAT(renderNext(squareSynth, 200), Catch::Matchers::Approx(expectedWave(0, 200, gridSquare)).margin(margin));

    auto triangleSynth = makeSynth(periodOf100, beatrix::Waveform::triangle, a4);
    triangleSynth.noteOn();
    CHECK_THAT(renderNext(triangleSynth, 200), Catch::Matchers::Approx(expectedWave(0, 200, triangle)).margin(margin));
}

TEST_CASE("saw_and_square_are_band_limited")
{
    // At 1100 Hz, 440 Hz advances the phase by 0.4 per sample: 0, 0.4, 0.8, 0.2, 0.6, 0. The jumps fall between
    // samples, and polyBLEP pulls the samples on both sides of a jump towards each other. A plain saw would jump from
    // 0.6 to -0.6 between the 3rd and 4th sample; band-limited it goes from 0.35 to -0.35.
    auto saw = makeSynth(1100.0, beatrix::Waveform::saw, a4);
    saw.noteOn();
    CHECK_THAT(renderNext(saw, 6),
               Catch::Matchers::Approx(Samples{0.0F, -0.2F, 0.35F, -0.35F, 0.2F, 0.0F}).margin(margin));

    // A plain square would be 1, 1, -1, 1, -1, 1.
    auto square = makeSynth(1100.0, beatrix::Waveform::square, a4);
    square.noteOn();
    CHECK_THAT(renderNext(square, 6),
               Catch::Matchers::Approx(Samples{0.0F, 0.4375F, -0.6875F, 0.6875F, -0.4375F, 0.0F}).margin(margin));
}

TEST_CASE("square_falls_at_exactly_half_the_cycle")
{
    // At 1760 Hz, 440 Hz advances the phase by exactly 0.25: the falling jump lands on the 3rd sample, which polyBLEP
    // puts at its midpoint, 0.
    auto square = makeSynth(1760.0, beatrix::Waveform::square, a4);
    square.noteOn();

    CHECK_THAT(renderNext(square, 4), Catch::Matchers::Approx(Samples{0.0F, 1.0F, 0.0F, -1.0F}).margin(margin));
}

TEST_CASE("note_off_ends_the_tone")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);
    synth.noteOn();
    static_cast<void>(renderNext(synth, 30));

    synth.noteOff();

    CHECK(renderNext(synth, 30) == zeros(30));
}

TEST_CASE("synth_reset_silences_the_tone")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);
    synth.noteOn();
    static_cast<void>(renderNext(synth, 30));

    synth.reset();

    CHECK(renderNext(synth, 30) == zeros(30));
}

TEST_CASE("synth_is_silent_before_the_first_note")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);

    CHECK(renderNext(synth, 30) == zeros(30));
}

TEST_CASE("tone_continues_across_blocks")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);
    synth.noteOn();
    static_cast<void>(renderNext(synth, 30));

    CHECK_THAT(renderNext(synth, 30), Catch::Matchers::Approx(expectedWave(30, 30, sine)).margin(margin));
}

TEST_CASE("note_on_restarts_the_phase")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);
    synth.noteOn();
    static_cast<void>(renderNext(synth, 30));

    synth.noteOn();

    // For 5 ms (220 samples) the old note fades out next to the new one (see SynthEnvelopeTests.cpp); after that only
    // the new note is left, 220 samples after its phase 0.
    static_cast<void>(renderNext(synth, 220));
    CHECK_THAT(renderNext(synth, 30), Catch::Matchers::Approx(expectedWave(220, 30, sine)).margin(margin));
}

TEST_CASE("synth_render_adds_into_the_given_range_of_the_buffer")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::triangle, a4);
    auto buffer = outputBuffer(6);
    buffer.setSample(0, 2, 1.0F);
    buffer.setSample(1, 2, 1.0F);

    synth.noteOn();
    synth.render(buffer, 2, 3);

    const Samples expected{0.0F, 0.0F, 1.0F, 0.04F, 0.08F, 0.0F};
    CHECK_THAT(read(buffer, 0, 0, 6), Catch::Matchers::Approx(expected).margin(margin));
    CHECK_THAT(read(buffer, 1, 0, 6), Catch::Matchers::Approx(expected).margin(margin));
}

TEST_CASE("synth_gain_is_applied")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::triangle, a4, -6.0F);
    synth.noteOn();

    const float gain = juce::Decibels::decibelsToGain(-6.0F);
    CHECK_THAT(renderNext(synth, 3), Catch::Matchers::Approx(Samples{0.0F, 0.04F * gain, 0.08F * gain}).margin(margin));
}

TEST_CASE("synth_min_gain_is_silence")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::triangle, a4, beatrix::minGainDb);
    synth.noteOn();

    CHECK(renderNext(synth, 30) == zeros(30));
}

TEST_CASE("update_changes_pitch_and_waveform_from_the_next_block")
{
    auto synth = makeSynth(periodOf100, beatrix::Waveform::sine, a4);
    synth.noteOn();
    static_cast<void>(renderNext(synth, 25));

    // A5 (880 Hz) has 50 samples per cycle; the phase goes on from 0.25, the peak of the triangle.
    setParams(synth, beatrix::Waveform::triangle, a4 + 12);

    CHECK_THAT(renderNext(synth, 3), Catch::Matchers::Approx(Samples{1.0F, 0.92F, 0.84F}).margin(margin));
}

TEST_CASE("synth_defaults_to_a_c3_saw_at_44_1_khz")
{
    beatrix::SynthInstrument synth;
    synth.noteOn();

    // Without prepare() and update() it plays like a synth prepared for 44.1 kHz with the default SynthParams: a C3
    // saw with the default envelope and filter.
    beatrix::SynthInstrument configured;
    configured.prepare(44100.0, 512);
    beatrix::Channel channel;
    channel.setInstrument(beatrix::InstrumentType::synth);
    configured.update(channel);
    configured.noteOn();

    CHECK(renderNext(synth, 1000) == renderNext(configured, 1000));
    CHECK(channel.synth().note == 48);
    CHECK(channel.synth().waveform == beatrix::Waveform::saw);
}
