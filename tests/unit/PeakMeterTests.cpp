#include <beatrix/engine/PeakMeter.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cstddef>

namespace
{
using Samples = std::array<float, 4>;

// A stereo buffer of four samples: the left channel holds {l0, l1, l2, l3} and the right channel {r0, r1, r2, r3}.
juce::AudioBuffer<float> stereo(const Samples& left, const Samples& right)
{
    juce::AudioBuffer<float> buffer(2, 4);
    for (std::size_t i = 0; i < left.size(); ++i)
    {
        buffer.setSample(0, static_cast<int>(i), left.at(i));
        buffer.setSample(1, static_cast<int>(i), right.at(i));
    }
    return buffer;
}
} // namespace

TEST_CASE("peak_is_the_largest_absolute_sample")
{
    const auto buffer = stereo({0.1F, -0.6F, 0.3F, 0.2F}, {-0.25F, 0.5F, 0.0F, 0.75F});
    beatrix::PeakMeter meter;

    meter.measure(buffer, 0, 4);

    const auto peak = meter.take();
    CHECK(peak.left == 0.6F);
    CHECK(peak.right == 0.75F);
}

TEST_CASE("peak_covers_only_the_measured_range")
{
    const auto buffer = stereo({0.9F, 0.2F, 0.3F, 0.8F}, {0.8F, 0.1F, 0.4F, 0.9F});
    beatrix::PeakMeter meter;

    meter.measure(buffer, 1, 2);

    const auto peak = meter.take();
    CHECK(peak.left == 0.3F);
    CHECK(peak.right == 0.4F);
}

TEST_CASE("peak_resets_after_reading")
{
    const auto buffer = stereo({0.5F, 0.0F, 0.0F, 0.0F}, {0.5F, 0.0F, 0.0F, 0.0F});
    beatrix::PeakMeter meter;
    meter.measure(buffer, 0, 4);
    static_cast<void>(meter.take());

    const auto peak = meter.take();

    CHECK(peak.left == 0.0F);
    CHECK(peak.right == 0.0F);
}

TEST_CASE("peak_keeps_the_largest_value_across_blocks")
{
    const auto loud = stereo({0.8F, 0.0F, 0.0F, 0.0F}, {0.0F, 0.7F, 0.0F, 0.0F});
    const auto quiet = stereo({0.2F, 0.0F, 0.0F, 0.0F}, {0.0F, 0.9F, 0.0F, 0.0F});
    beatrix::PeakMeter meter;

    meter.measure(loud, 0, 4);
    meter.measure(quiet, 0, 4);

    const auto peak = meter.take();
    CHECK(peak.left == 0.8F); // the quieter second block does not lower it
    CHECK(peak.right == 0.9F);
}

TEST_CASE("silence_has_no_peak_and_does_not_clip")
{
    const auto buffer = stereo({0.0F, 0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F, 0.0F});
    beatrix::PeakMeter meter;

    meter.measure(buffer, 0, 4);

    CHECK(meter.take().left == 0.0F);
    CHECK_FALSE(meter.clipped());
}

TEST_CASE("clip_latches_above_zero_dbfs_until_reset")
{
    const auto loud = stereo({0.0F, 1.5F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F, 0.0F});
    const auto quiet = stereo({0.1F, 0.0F, 0.0F, 0.0F}, {0.1F, 0.0F, 0.0F, 0.0F});
    beatrix::PeakMeter meter;

    meter.measure(loud, 0, 4);
    meter.measure(quiet, 0, 4);      // a later quiet block does not clear the clip
    static_cast<void>(meter.take()); // reading the peak does not clear it either

    CHECK(meter.clipped());
    meter.resetClip();
    CHECK_FALSE(meter.clipped());
}

TEST_CASE("exactly_zero_dbfs_does_not_clip")
{
    const auto buffer = stereo({1.0F, -1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F, 0.0F});
    beatrix::PeakMeter meter;

    meter.measure(buffer, 0, 4);

    CHECK_FALSE(meter.clipped());
    CHECK(meter.take().left == 1.0F);
}

TEST_CASE("negative_samples_above_zero_dbfs_clip_on_either_channel")
{
    const auto left = stereo({-1.2F, 0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F, 0.0F});
    const auto right = stereo({0.0F, 0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, -1.2F, 0.0F});
    beatrix::PeakMeter leftMeter;
    beatrix::PeakMeter rightMeter;

    leftMeter.measure(left, 0, 4);
    rightMeter.measure(right, 0, 4);

    CHECK(leftMeter.clipped());
    CHECK(rightMeter.clipped());
}
