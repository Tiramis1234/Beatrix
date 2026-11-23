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
