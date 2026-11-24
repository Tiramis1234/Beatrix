#include <beatrix/gui/SynthShapes.h>
#include <beatrix/gui/ValueText.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

using Catch::Approx;

TEST_CASE("duration_text_switches_from_ms_to_seconds")
{
    CHECK(beatrix::durationText(0.0) == "0 ms");
    CHECK(beatrix::durationText(5.0) == "5 ms");
    CHECK(beatrix::durationText(180.4) == "180 ms");
    CHECK(beatrix::durationText(999.0) == "999 ms");
    CHECK(beatrix::durationText(999.6) == "1.00 s"); // rounds to a whole second
    CHECK(beatrix::durationText(1500.0) == "1.50 s");
    CHECK(beatrix::durationText(5000.0) == "5.00 s");
}

TEST_CASE("percent_text_shows_a_fraction_in_whole_percent")
{
    CHECK(beatrix::percentText(0.0) == "0 %");
    CHECK(beatrix::percentText(0.6) == "60 %");
    CHECK(beatrix::percentText(0.706) == "71 %"); // rounds to the nearest percent
    CHECK(beatrix::percentText(1.0) == "100 %");
}

TEST_CASE("frequency_text_switches_from_hz_to_khz")
{
    CHECK(beatrix::frequencyText(20.0) == "20 Hz");
    CHECK(beatrix::frequencyText(999.0) == "999 Hz");
    CHECK(beatrix::frequencyText(1000.0) == "1.0 kHz");
    CHECK(beatrix::frequencyText(2400.0) == "2.4 kHz");
    CHECK(beatrix::frequencyText(20000.0) == "20.0 kHz");
}

TEST_CASE("note_name_counts_octaves_from_middle_c_as_c4")
{
    CHECK(beatrix::noteName(48) == "C3");
    CHECK(beatrix::noteName(60) == "C4");
    CHECK(beatrix::noteName(61) == "C#4");
    CHECK(beatrix::noteName(47) == "B2");
    CHECK(beatrix::noteName(0) == "C-1");
    CHECK(beatrix::noteName(127) == "G9");
}

TEST_CASE("waveform_level_draws_one_cycle_of_each_shape")
{
    using beatrix::Waveform;
    using beatrix::waveformLevel;

    CHECK(waveformLevel(Waveform::sine, 0.0) == Approx(0.0).margin(1e-6));
    CHECK(waveformLevel(Waveform::sine, 0.25) == Approx(1.0));
    CHECK(waveformLevel(Waveform::sine, 0.75) == Approx(-1.0));

    CHECK(waveformLevel(Waveform::saw, 0.0) == Approx(-1.0));
    CHECK(waveformLevel(Waveform::saw, 0.5) == Approx(0.0).margin(1e-6));
    CHECK(waveformLevel(Waveform::saw, 0.75) == Approx(0.5));

    CHECK(waveformLevel(Waveform::square, 0.0) == 1.0F);
    CHECK(waveformLevel(Waveform::square, 0.49) == 1.0F);
    CHECK(waveformLevel(Waveform::square, 0.5) == -1.0F);

    CHECK(waveformLevel(Waveform::triangle, 0.0) == Approx(0.0).margin(1e-6));
    CHECK(waveformLevel(Waveform::triangle, 0.125) == Approx(0.5));
    CHECK(waveformLevel(Waveform::triangle, 0.25) == Approx(1.0));
    CHECK(waveformLevel(Waveform::triangle, 0.5) == Approx(0.0).margin(1e-6));
    CHECK(waveformLevel(Waveform::triangle, 0.75) == Approx(-1.0));
    CHECK(waveformLevel(Waveform::triangle, 0.875) == Approx(-0.5));
}

TEST_CASE("envelope_points_share_the_width_between_the_stages")
{
    beatrix::SynthParams params;
    params.attackMs = 100.0F;
    params.decayMs = 200.0F;
    params.sustain = 0.5F;
    params.releaseMs = 300.0F;

    // Attack, decay and release share three quarters of the width by their length; sustain holds the last quarter.
    const auto points = beatrix::envelopePoints(params);

    CHECK(points.at(0) == juce::Point<float>(0.0F, 0.0F));
    CHECK(points.at(1).x == Approx(0.125));
    CHECK(points.at(1).y == 1.0F);
    CHECK(points.at(2).x == Approx(0.375));
    CHECK(points.at(2).y == 0.5F);
    CHECK(points.at(3).x == Approx(0.625));
    CHECK(points.at(3).y == 0.5F);
    CHECK(points.at(4).x == Approx(1.0));
    CHECK(points.at(4).y == 0.0F);
}

TEST_CASE("envelope_without_any_stage_length_keeps_only_the_sustain")
{
    beatrix::SynthParams params;
    params.attackMs = 0.0F;
    params.decayMs = 0.0F;
    params.sustain = 0.25F;
    params.releaseMs = 0.0F;

    const auto points = beatrix::envelopePoints(params);

    CHECK(points.at(1) == juce::Point<float>(0.0F, 1.0F));
    CHECK(points.at(2) == juce::Point<float>(0.0F, 0.25F));
    CHECK(points.at(3) == juce::Point<float>(0.25F, 0.25F));
    CHECK(points.at(4) == juce::Point<float>(0.25F, 0.0F));
}

TEST_CASE("map_to_area_puts_zero_at_the_bottom_left")
{
    const juce::Rectangle<float> area(10.0F, 20.0F, 200.0F, 100.0F);

    CHECK(beatrix::mapToArea({0.0F, 0.0F}, area) == juce::Point<float>(10.0F, 120.0F));
    CHECK(beatrix::mapToArea({1.0F, 1.0F}, area) == juce::Point<float>(210.0F, 20.0F));
    CHECK(beatrix::mapToArea({0.25F, 0.5F}, area) == juce::Point<float>(60.0F, 70.0F));
}

TEST_CASE("waveform_points_draw_four_cycles_across_the_area")
{
    // 256 points wide, so point n sits at x = 10 + n; the level fills 80% of the height around the middle (70).
    const juce::Rectangle<float> area(10.0F, 20.0F, 256.0F, 100.0F);

    const auto points = beatrix::waveformPoints(beatrix::Waveform::saw, area);

    REQUIRE(points.size() == 257);
    CHECK(points.at(0) == juce::Point<float>(10.0F, 110.0F));
    CHECK(points.at(32).x == Approx(42.0));
    CHECK(points.at(32).y == Approx(70.0));
    CHECK(points.at(64) == juce::Point<float>(74.0F, 110.0F)); // the second cycle starts low again
    CHECK(points.at(256).x == Approx(266.0));
    CHECK(points.at(256).y == Approx(30.0)); // the last cycle ends at its peak
}

TEST_CASE("waveform_points_follow_the_waveform")
{
    const juce::Rectangle<float> area(0.0F, 0.0F, 256.0F, 100.0F);

    const auto square = beatrix::waveformPoints(beatrix::Waveform::square, area);
    CHECK(square.at(16).y == Approx(10.0));
    CHECK(square.at(48).y == Approx(90.0));

    const auto sine = beatrix::waveformPoints(beatrix::Waveform::sine, area);
    CHECK(sine.at(0).y == Approx(50.0));
    CHECK(sine.at(16).y == Approx(10.0));
}

TEST_CASE("path_through_joins_the_points_in_order")
{
    const auto path = beatrix::pathThrough({{5.0F, 5.0F}, {15.0F, 10.0F}, {25.0F, 5.0F}});

    CHECK(path.getBounds() == juce::Rectangle<float>(5.0F, 5.0F, 20.0F, 5.0F));
    CHECK(path.getCurrentPosition() == juce::Point<float>(25.0F, 5.0F));
}
