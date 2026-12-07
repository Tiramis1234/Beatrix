#include <beatrix/engine/MixerTrackProcessor.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerTrack.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int blockSize = 512;
constexpr float level = 0.5F;

// The gain of -6 dB, which is a little more than one half.
const float minusSixDbGain = juce::Decibels::decibelsToGain(-6.0F);

beatrix::MixerTrack trackWithVolume(float volumeDb)
{
    beatrix::MixerTrack track;
    track.volumeDb = volumeDb;
    return track;
}

beatrix::MixerTrack trackWithPan(float pan)
{
    beatrix::MixerTrack track;
    track.pan = pan;
    return track;
}

juce::AudioBuffer<float> filledBuffer(int numSamples, float left, float right)
{
    juce::AudioBuffer<float> buffer(2, numSamples);
    juce::FloatVectorOperations::fill(buffer.getWritePointer(0), left, numSamples);
    juce::FloatVectorOperations::fill(buffer.getWritePointer(1), right, numSamples);
    return buffer;
}

juce::AudioBuffer<float> filledBuffer(int numSamples)
{
    return filledBuffer(numSamples, level, level);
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

// True when every sample of the channel is within margin of value.
bool channelIsWithin(const juce::AudioBuffer<float>& buffer, int channel, float value, float margin)
{
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        if (std::abs(buffer.getSample(channel, i) - value) > margin)
        {
            return false;
        }
    }
    return true;
}

// True when the first channel never rises, never falls by more than a little in one sample, and the second channel
// is identical to it.
bool fallsInSmallSteps(const juce::AudioBuffer<float>& buffer)
{
    float previous = 1.0F;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float value = buffer.getSample(0, i);
        if (value > previous || previous - value >= 0.0015F || buffer.getSample(1, i) != value)
        {
            return false;
        }
        previous = value;
    }
    return true;
}

// True when neither channel moves by 0.002 or more from one sample to the next and left² + right² stays at 1.
bool pansInSmallStepsAtConstantPower(const juce::AudioBuffer<float>& buffer)
{
    for (int i = 1; i < buffer.getNumSamples(); ++i)
    {
        const float left = buffer.getSample(0, i);
        const float right = buffer.getSample(1, i);
        if (std::abs(left - buffer.getSample(0, i - 1)) >= 0.002F ||
            std::abs(right - buffer.getSample(1, i - 1)) >= 0.002F ||
            std::abs((left * left) + (right * right) - 1.0F) > 1e-5F)
        {
            return false;
        }
    }
    return true;
}
} // namespace

TEST_CASE("zero_db_leaves_the_signal_unchanged")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(256, 0.25F, -0.75F);

    processor.process(buffer, 0, 256, trackWithVolume(0.0F));

    CHECK(channelIsWithin(buffer, 0, 0.25F, 0.0F));
    CHECK(channelIsWithin(buffer, 1, -0.75F, 0.0F));
}

TEST_CASE("minus_six_db_halves_the_amplitude")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(256, 0.5F, -1.0F);

    processor.process(buffer, 0, 256, trackWithVolume(-6.0F));

    // The first block takes the volume at once: the track does not fade in when playback starts.
    CHECK(channelIsWithin(buffer, 0, 0.5F * minusSixDbGain, 1e-6F));
    CHECK(channelIsWithin(buffer, 1, -1.0F * minusSixDbGain, 1e-6F));
    CHECK(buffer.getSample(0, 0) == Catch::Approx(0.25F).margin(0.002));
}

TEST_CASE("maximum_volume_boosts_by_six_db")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(64);

    processor.process(buffer, 0, 64, trackWithVolume(beatrix::maxGainDb));

    CHECK(buffer.getSample(0, 63) == Catch::Approx(level * juce::Decibels::decibelsToGain(6.0F)).margin(1e-6));
    CHECK(buffer.getSample(1, 63) == Catch::Approx(1.0F).margin(0.01));
}

TEST_CASE("minimum_volume_is_silent")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);

    SECTION("at_the_minimum")
    {
        auto buffer = filledBuffer(256);

        processor.process(buffer, 0, 256, trackWithVolume(beatrix::minGainDb));

        CHECK(hasLevel(buffer, 0, 256, 0.0F));
    }

    SECTION("just_above_the_minimum")
    {
        auto buffer = filledBuffer(256);

        processor.process(buffer, 0, 256, trackWithVolume(beatrix::minGainDb + 1.0F));

        CHECK(buffer.getSample(0, 255) > 0.0F);
        CHECK(buffer.getSample(0, 255) < 0.001F);
    }
}

TEST_CASE("only_the_given_range_is_changed")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(128);

    processor.process(buffer, 32, 64, trackWithVolume(beatrix::minGainDb));

    CHECK(hasLevel(buffer, 0, 32, level));
    CHECK(hasLevel(buffer, 32, 96, 0.0F));
    CHECK(hasLevel(buffer, 96, 128, level));
}

TEST_CASE("volume_change_is_smoothed_without_jumps")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize); // 20 ms are 960 samples
    auto settle = filledBuffer(64, 1.0F, 1.0F);
    processor.process(settle, 0, 64, trackWithVolume(0.0F));

    auto buffer = filledBuffer(2048, 1.0F, 1.0F);
    processor.process(buffer, 0, 2048, trackWithVolume(beatrix::minGainDb));

    // The gain falls in even steps from 1 to 0 over about 20 ms, then stays at 0.
    CHECK(buffer.getSample(0, 0) > 0.99F);
    CHECK(buffer.getSample(0, 480) == Catch::Approx(0.5F).margin(0.02));
    CHECK(buffer.getSample(0, 960) < 0.01F);
    CHECK(hasLevel(buffer, 1000, 2048, 0.0F));
    // 1 / 960 per sample, so no click.
    CHECK(fallsInSmallSteps(buffer));
}

TEST_CASE("smoothing_goes_up_too_and_continues_across_blocks")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);
    auto settle = filledBuffer(64, 1.0F, 1.0F);
    processor.process(settle, 0, 64, trackWithVolume(beatrix::minGainDb));

    auto first = filledBuffer(480, 1.0F, 1.0F);
    auto second = filledBuffer(480, 1.0F, 1.0F);
    processor.process(first, 0, 480, trackWithVolume(0.0F));
    processor.process(second, 0, 480, trackWithVolume(0.0F));

    // Halfway up after the first block, and the second block carries on from there.
    CHECK(first.getSample(0, 0) < 0.01F);
    CHECK(first.getSample(0, 479) == Catch::Approx(0.5F).margin(0.02));
    CHECK(second.getSample(0, 0) == Catch::Approx(first.getSample(0, 479) + (1.0F / 960.0F)).margin(1e-4));
    CHECK(second.getSample(0, 479) > 0.99F);
}

TEST_CASE("prepare_sets_the_ramp_length_and_forgets_the_old_volume")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);
    auto settle = filledBuffer(64, 1.0F, 1.0F);
    processor.process(settle, 0, 64, trackWithVolume(0.0F));

    processor.prepare(96000.0, blockSize); // 20 ms are 1920 samples
    auto buffer = filledBuffer(2048, 1.0F, 1.0F);
    processor.process(buffer, 0, 2048, trackWithVolume(-6.0F));
    // The first block after prepare() starts at the new volume.
    CHECK(hasLevel(buffer, 0, 2048, buffer.getSample(0, 0)));
    CHECK(buffer.getSample(0, 0) == Catch::Approx(minusSixDbGain).margin(1e-6));

    auto ramp = filledBuffer(2048, 1.0F, 1.0F);
    processor.process(ramp, 0, 2048, trackWithVolume(beatrix::minGainDb));
    CHECK(ramp.getSample(0, 960) > 0.2F);
    CHECK(ramp.getSample(0, 960) < 0.35F);
    CHECK(ramp.getSample(0, 1919) < 0.01F);
}

TEST_CASE("reset_forgets_the_old_volume_and_keeps_the_ramp_length")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize); // 20 ms are 960 samples
    auto loud = filledBuffer(64, 1.0F, 1.0F);
    processor.process(loud, 0, 64, trackWithVolume(0.0F));

    processor.reset();
    auto silent = filledBuffer(64, 1.0F, 1.0F);
    processor.process(silent, 0, 64, trackWithVolume(beatrix::minGainDb));
    auto ramp = filledBuffer(480, 1.0F, 1.0F);
    processor.process(ramp, 0, 480, trackWithVolume(0.0F));

    // The first block after reset() takes the volume at once, and the next change still ramps over 960 samples.
    CHECK(hasLevel(silent, 0, 64, 0.0F));
    CHECK(ramp.getSample(0, 479) == Catch::Approx(0.5F).margin(0.02));
}

TEST_CASE("hard_left_silences_the_right_channel")
{
    beatrix::MixerTrackProcessor processor;
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(256, 0.25F, -0.75F);

    processor.process(buffer, 0, 256, trackWithPan(-1.0F));

    CHECK(channelIsWithin(buffer, 0, 0.25F, 1e-6F));
    CHECK(channelIsWithin(buffer, 1, 0.0F, 1e-6F));
}

TEST_CASE("hard_right_silences_the_left_channel")
{
    beatrix::MixerTrackProcessor processor;
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(256, 0.25F, -0.75F);

    processor.process(buffer, 0, 256, trackWithPan(1.0F));

    CHECK(channelIsWithin(buffer, 0, 0.0F, 1e-6F));
    CHECK(channelIsWithin(buffer, 1, -0.75F, 1e-6F));
}

TEST_CASE("master_processor_ignores_pan")
{
    beatrix::MixerTrackProcessor processor(false);
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(256, 0.25F, -0.75F);

    processor.process(buffer, 0, 256, trackWithPan(-1.0F));

    CHECK(channelIsWithin(buffer, 0, 0.25F, 0.0F));
    CHECK(channelIsWithin(buffer, 1, -0.75F, 0.0F));
}

TEST_CASE("centre_gives_equal_levels")
{
    beatrix::MixerTrackProcessor processor;
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(256, level, level);

    processor.process(buffer, 0, 256, trackWithPan(0.0F));

    // cos(π/4) = sin(π/4): about -3 dB in each channel.
    CHECK(hasLevel(buffer, 0, 256, buffer.getSample(0, 0)));
    CHECK(buffer.getSample(0, 0) == Catch::Approx(level * std::sqrt(0.5F)).margin(1e-6));
}

TEST_CASE("pan_law_keeps_constant_power")
{
    // pan, cos θ and sin θ for θ = (pan + 1) · π/4.
    const auto [pan, expectedLeft, expectedRight] = GENERATE(table<float, float, float>({
        {-0.5F, 0.9238795F, 0.3826834F},
        {0.25F, 0.5555702F, 0.8314696F},
        {0.5F, 0.3826834F, 0.9238795F},
    }));
    beatrix::MixerTrackProcessor processor;
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(64, 1.0F, 1.0F);

    processor.process(buffer, 0, 64, trackWithPan(pan));

    const float left = buffer.getSample(0, 63);
    const float right = buffer.getSample(1, 63);
    CHECK(left == Catch::Approx(expectedLeft).margin(1e-6));
    CHECK(right == Catch::Approx(expectedRight).margin(1e-6));
    CHECK((left * left) + (right * right) == Catch::Approx(1.0F).margin(1e-6));
}

TEST_CASE("first_block_takes_the_pan_at_once")
{
    beatrix::MixerTrackProcessor processor;
    processor.prepare(sampleRate, blockSize);
    auto left = filledBuffer(64, 1.0F, 1.0F);
    processor.process(left, 0, 64, trackWithPan(-1.0F));

    processor.reset();
    auto right = filledBuffer(64, 1.0F, 1.0F);
    processor.process(right, 0, 64, trackWithPan(1.0F));

    // After prepare() and after reset() the pan applies from the first sample: a loaded project does not sweep.
    CHECK(channelIsWithin(left, 1, 0.0F, 1e-6F));
    CHECK(channelIsWithin(right, 0, 0.0F, 1e-6F));
}

TEST_CASE("pan_change_is_smoothed_without_jumps")
{
    beatrix::MixerTrackProcessor processor;
    processor.prepare(sampleRate, blockSize); // 20 ms are 960 samples
    auto settle = filledBuffer(64, 1.0F, 1.0F);
    processor.process(settle, 0, 64, trackWithPan(-1.0F));

    auto buffer = filledBuffer(2048, 1.0F, 1.0F);
    processor.process(buffer, 0, 2048, trackWithPan(1.0F));

    // The pan moves from hard left to hard right over about 20 ms and passes the centre halfway.
    CHECK(buffer.getSample(0, 0) > 0.99F);
    CHECK(buffer.getSample(0, 480) == Catch::Approx(std::sqrt(0.5F)).margin(0.01));
    CHECK(buffer.getSample(1, 480) == Catch::Approx(std::sqrt(0.5F)).margin(0.01));
    CHECK(buffer.getSample(0, 1000) == Catch::Approx(0.0F).margin(1e-6));
    CHECK(buffer.getSample(1, 2047) == Catch::Approx(1.0F).margin(1e-6));
    // No click: (π/2) / 960 per sample at most, and the power stays constant along the way.
    CHECK(pansInSmallStepsAtConstantPower(buffer));
}
