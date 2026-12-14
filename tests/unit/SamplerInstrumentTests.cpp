#include <beatrix/engine/SamplerInstrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace
{
using Samples = std::vector<float>;

// The left channel holds (i + 1) / 8 and the right channel its negative, so every position is told apart and all
// values are exact in float.
std::shared_ptr<const juce::AudioBuffer<float>> rampSample(int length, int channels = 2)
{
    auto buffer = std::make_shared<juce::AudioBuffer<float>>(channels, length);
    for (int channel = 0; channel < channels; ++channel)
    {
        const float sign = channel == 1 ? -1.0F : 1.0F;
        for (int i = 0; i < length; ++i)
        {
            buffer->setSample(channel, i, sign * static_cast<float>(i + 1) / 8.0F);
        }
    }
    return buffer;
}

// A silent output buffer with a stereo pair of the given length.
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

// A sampler that holds the given sample and is prepared.
beatrix::SamplerInstrument makeSampler(std::shared_ptr<const juce::AudioBuffer<float>> sample)
{
    beatrix::SamplerInstrument sampler;
    sampler.prepare(48000.0, 512);
    sampler.setSample(std::move(sample));
    return sampler;
}

void setGain(beatrix::SamplerInstrument& sampler, float gainDb)
{
    beatrix::Channel channel;
    beatrix::SamplerParams params;
    params.gainDb = gainDb;
    channel.setSampler(params);
    sampler.update(channel);
}

void setPitch(beatrix::SamplerInstrument& sampler, float semitones)
{
    beatrix::Channel channel;
    beatrix::SamplerParams params;
    params.pitchSemitones = semitones;
    channel.setSampler(params);
    sampler.update(channel);
}

// The number of frames from the first one up to the last that is not silent.
int soundingLength(const juce::AudioBuffer<float>& buffer)
{
    int length = 0;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        if (buffer.getSample(0, i) != 0.0F)
        {
            length = i + 1;
        }
    }
    return length;
}
} // namespace

TEST_CASE("note_on_plays_the_sample_from_the_start")
{
    auto sampler = makeSampler(rampSample(4));
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);
    CHECK(read(buffer, 0, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F}); // silent before the first note

    sampler.noteOn();
    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.125F, 0.25F, 0.375F, 0.5F});
    CHECK(read(buffer, 1, 0, 4) == Samples{-0.125F, -0.25F, -0.375F, -0.5F});
}

TEST_CASE("render_adds_into_the_given_range_of_the_buffer")
{
    auto sampler = makeSampler(rampSample(4));
    auto buffer = outputBuffer(6);
    buffer.setSample(0, 2, 1.0F);
    buffer.setSample(1, 2, 1.0F);

    sampler.noteOn();
    sampler.render(buffer, 2, 3);

    CHECK(read(buffer, 0, 0, 6) == Samples{0.0F, 0.0F, 1.125F, 0.25F, 0.375F, 0.0F});
    CHECK(read(buffer, 1, 0, 6) == Samples{0.0F, 0.0F, 0.875F, -0.25F, -0.375F, 0.0F});
}

TEST_CASE("sample_plays_to_the_end_then_stops")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.noteOn();

    auto first = outputBuffer(3);
    sampler.render(first, 0, 3);
    CHECK(read(first, 0, 0, 3) == Samples{0.125F, 0.25F, 0.375F});

    auto second = outputBuffer(3);
    sampler.render(second, 0, 3);
    CHECK(read(second, 0, 0, 3) == Samples{0.5F, 0.0F, 0.0F}); // the last sample, then silence

    auto third = outputBuffer(3);
    sampler.render(third, 0, 3);
    CHECK(read(third, 0, 0, 3) == Samples{0.0F, 0.0F, 0.0F});
}

TEST_CASE("sample_that_ends_exactly_at_the_block_end_does_not_play_again")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.noteOn();

    auto first = outputBuffer(4);
    sampler.render(first, 0, 4);
    auto second = outputBuffer(4);
    sampler.render(second, 0, 4);

    CHECK(read(second, 0, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F});
}

TEST_CASE("retrigger_cuts_the_previous_voice")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.noteOn();
    auto first = outputBuffer(2);
    sampler.render(first, 0, 2);

    sampler.noteOn();
    auto second = outputBuffer(4);
    sampler.render(second, 0, 4);

    // One voice: the new note starts over from the first sample and the old tail is gone.
    CHECK(read(second, 0, 0, 4) == Samples{0.125F, 0.25F, 0.375F, 0.5F});
}

TEST_CASE("retrigger_after_the_sample_ended_plays_it_again")
{
    auto sampler = makeSampler(rampSample(2));
    sampler.noteOn();
    auto first = outputBuffer(4);
    sampler.render(first, 0, 4);

    sampler.noteOn();
    auto second = outputBuffer(4);
    sampler.render(second, 0, 4);

    CHECK(read(second, 0, 0, 4) == Samples{0.125F, 0.25F, 0.0F, 0.0F});
}

TEST_CASE("note_off_does_not_stop_the_voice")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.noteOn();
    auto first = outputBuffer(2);
    sampler.render(first, 0, 2);

    sampler.noteOff();
    auto second = outputBuffer(2);
    sampler.render(second, 0, 2);

    CHECK(read(second, 0, 0, 2) == Samples{0.375F, 0.5F});
}

TEST_CASE("note_off_does_not_start_a_voice")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.noteOff();
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F});
}

TEST_CASE("sampler_reset_silences_the_tail")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.noteOn();
    auto first = outputBuffer(2);
    sampler.render(first, 0, 2);

    sampler.reset();
    auto second = outputBuffer(2);
    sampler.render(second, 0, 2);
    CHECK(read(second, 0, 0, 2) == Samples{0.0F, 0.0F});
    CHECK(read(second, 1, 0, 2) == Samples{0.0F, 0.0F});

    // The next note plays the whole sample again.
    sampler.noteOn();
    auto third = outputBuffer(4);
    sampler.render(third, 0, 4);
    CHECK(read(third, 0, 0, 4) == Samples{0.125F, 0.25F, 0.375F, 0.5F});
}

TEST_CASE("gain_is_applied")
{
    auto sampler = makeSampler(rampSample(2));
    setGain(sampler, -6.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(2);

    sampler.render(buffer, 0, 2);

    const float gain = juce::Decibels::decibelsToGain(-6.0F);
    CHECK(buffer.getSample(0, 0) == Catch::Approx(0.125F * gain));
    CHECK(buffer.getSample(0, 1) == Catch::Approx(0.25F * gain));
    CHECK(buffer.getSample(1, 1) == Catch::Approx(-0.25F * gain));
}

TEST_CASE("gain_follows_the_latest_update")
{
    auto sampler = makeSampler(rampSample(2));
    setGain(sampler, -6.0F);
    setGain(sampler, 6.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(2);

    sampler.render(buffer, 0, 2);

    CHECK(buffer.getSample(0, 0) == Catch::Approx(0.125F * juce::Decibels::decibelsToGain(6.0F)));
}

TEST_CASE("minimum_gain_is_silent")
{
    auto sampler = makeSampler(rampSample(2));
    setGain(sampler, beatrix::minGainDb);
    sampler.noteOn();
    auto buffer = outputBuffer(2);

    sampler.render(buffer, 0, 2);

    CHECK(read(buffer, 0, 0, 2) == Samples{0.0F, 0.0F});
    CHECK(read(buffer, 1, 0, 2) == Samples{0.0F, 0.0F});
}

TEST_CASE("gain_just_above_the_minimum_is_audible")
{
    auto sampler = makeSampler(rampSample(2));
    setGain(sampler, beatrix::minGainDb + 1.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(2);

    sampler.render(buffer, 0, 2);

    CHECK(buffer.getSample(0, 1) > 0.0F);
}

TEST_CASE("mono_sample_plays_on_both_channels")
{
    auto sampler = makeSampler(rampSample(3, 1));
    sampler.noteOn();
    auto buffer = outputBuffer(3);

    sampler.render(buffer, 0, 3);

    CHECK(read(buffer, 0, 0, 3) == Samples{0.125F, 0.25F, 0.375F});
    CHECK(read(buffer, 1, 0, 3) == Samples{0.125F, 0.25F, 0.375F});
}

TEST_CASE("instrument_without_sample_is_silent")
{
    beatrix::SamplerInstrument sampler;
    sampler.prepare(48000.0, 512);
    sampler.noteOn();
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F});
    CHECK(read(buffer, 1, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F});
}

TEST_CASE("sample_without_channels_is_silent")
{
    auto sampler = makeSampler(std::make_shared<juce::AudioBuffer<float>>(0, 4));
    sampler.noteOn();
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F});
}

TEST_CASE("empty_sample_is_silent")
{
    auto sampler = makeSampler(rampSample(0));
    sampler.noteOn();
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F});
}

TEST_CASE("setting_a_sample_cuts_the_playing_voice")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.noteOn();
    auto first = outputBuffer(2);
    sampler.render(first, 0, 2);

    sampler.setSample(rampSample(4));
    auto second = outputBuffer(2);
    sampler.render(second, 0, 2);
    CHECK(read(second, 0, 0, 2) == Samples{0.0F, 0.0F});

    sampler.noteOn();
    auto third = outputBuffer(2);
    sampler.render(third, 0, 2);
    CHECK(read(third, 0, 0, 2) == Samples{0.125F, 0.25F});
}

TEST_CASE("setting_no_sample_silences_the_instrument")
{
    auto sampler = makeSampler(rampSample(4));
    sampler.setSample(nullptr);
    sampler.noteOn();
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.0F, 0.0F, 0.0F, 0.0F});
}

TEST_CASE("octave_up_halves_the_length")
{
    auto sampler = makeSampler(rampSample(8));
    setPitch(sampler, 12.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(8);

    sampler.render(buffer, 0, 8);

    // Every second frame of the sample.
    CHECK(read(buffer, 0, 0, 8) == Samples{0.125F, 0.375F, 0.625F, 0.875F, 0.0F, 0.0F, 0.0F, 0.0F});
    CHECK(read(buffer, 1, 0, 4) == Samples{-0.125F, -0.375F, -0.625F, -0.875F});
    CHECK(soundingLength(buffer) == 4);
}

TEST_CASE("octave_down_doubles_the_length")
{
    auto sampler = makeSampler(rampSample(4));
    setPitch(sampler, -12.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(10);

    // Two blocks, so the position between two frames carries over the block end.
    sampler.render(buffer, 0, 3);
    sampler.render(buffer, 3, 7);

    // Each frame, then the point halfway to the next one; past the last frame the sample fades towards silence.
    CHECK(read(buffer, 0, 0, 10) ==
          Samples{0.125F, 0.1875F, 0.25F, 0.3125F, 0.375F, 0.4375F, 0.5F, 0.25F, 0.0F, 0.0F});
    CHECK(read(buffer, 1, 0, 8) == Samples{-0.125F, -0.1875F, -0.25F, -0.3125F, -0.375F, -0.4375F, -0.5F, -0.25F});
    CHECK(soundingLength(buffer) == 8);
}

TEST_CASE("pitch_plays_at_two_to_the_semitones_over_twelve")
{
    constexpr int length = 1000;
    auto sampler = makeSampler(rampSample(length));
    setPitch(sampler, 7.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(length);

    sampler.render(buffer, 0, length);

    // A fifth up: the frames k * 2^(7/12) below 1000 are k = 0 ... 667.
    const double rate = std::exp2(7.0 / 12.0);
    CHECK(soundingLength(buffer) == 668);
    for (const int frame : {1, 2, 100, 666})
    {
        INFO("frame " << frame);
        CHECK(buffer.getSample(0, frame) == Catch::Approx(((frame * rate) + 1.0) / 8.0).epsilon(1e-5));
    }
    // Past the last frame (999): its value faded by how far beyond it the position is.
    const double beyond = (667 * rate) - 999.0;
    CHECK(buffer.getSample(0, 667) == Catch::Approx((1.0 - beyond) * 1000.0 / 8.0).epsilon(1e-5));
}

TEST_CASE("pitch_follows_the_latest_update")
{
    auto sampler = makeSampler(rampSample(4));
    setPitch(sampler, 12.0F);
    setPitch(sampler, 0.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.125F, 0.25F, 0.375F, 0.5F});
}

TEST_CASE("pitched_mono_sample_plays_on_both_channels")
{
    auto sampler = makeSampler(rampSample(2, 1));
    setPitch(sampler, -12.0F);
    sampler.noteOn();
    auto buffer = outputBuffer(4);

    sampler.render(buffer, 0, 4);

    CHECK(read(buffer, 0, 0, 4) == Samples{0.125F, 0.1875F, 0.25F, 0.125F});
    CHECK(read(buffer, 1, 0, 4) == Samples{0.125F, 0.1875F, 0.25F, 0.125F});
}
