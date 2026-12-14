#include <beatrix/gui/EditorText.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>

using namespace beatrix::editorText;

TEST_CASE("gain_text_shows_one_decimal_and_minus_infinity_at_the_bottom")
{
    CHECK(gain(-3.0F) == "-3.0 dB");
    CHECK(gain(0.0F) == "0.0 dB");
    CHECK(gain(6.0F) == "+6.0 dB");
    CHECK(gain(-59.9F) == "-59.9 dB");
    CHECK(gain(beatrix::minGainDb) == juce::String::fromUTF8("-\xe2\x88\x9e dB"));
}

TEST_CASE("pitch_text_shows_whole_semitones_with_a_sign")
{
    CHECK(pitch(3.0F) == "+3 st");
    CHECK(pitch(0.0F) == "0 st");
    CHECK(pitch(-12.0F) == "-12 st");
    CHECK(pitch(beatrix::maxPitchSemitones) == "+24 st");
    CHECK(pitch(beatrix::minPitchSemitones) == "-24 st");
    CHECK(pitch(2.6F) == "+3 st");
    CHECK(pitch(0.4F) == "0 st");
    CHECK(pitch(-0.4F) == "0 st");
}

TEST_CASE("duration_text_switches_from_milliseconds_to_seconds")
{
    CHECK(duration(0.0F) == "0 ms");
    CHECK(duration(5.4F) == "5 ms");
    CHECK(duration(999.0F) == "999 ms");
    CHECK(duration(1000.0F) == "1.00 s");
    CHECK(duration(2000.0F) == "2.00 s");
}

TEST_CASE("frequency_text_switches_from_hertz_to_kilohertz")
{
    CHECK(frequency(20.0F) == "20 Hz");
    CHECK(frequency(999.0F) == "999 Hz");
    CHECK(frequency(1000.0F) == "1.0 kHz");
    CHECK(frequency(2400.0F) == "2.4 kHz");
    CHECK(frequency(20000.0F) == "20.0 kHz");
}

TEST_CASE("level_texts_show_percent_and_two_decimals")
{
    CHECK(percent(0.6F) == "60 %");
    CHECK(percent(1.0F) == "100 %");
    CHECK(decimal(0.35F) == "0.35");
    CHECK(decimal(0.0F) == "0.00");
}

TEST_CASE("note_name_puts_middle_c_in_octave_4")
{
    CHECK(noteName(60) == "C4");
    CHECK(noteName(48) == "C3");
    CHECK(noteName(61) == "C#4");
    CHECK(noteName(59) == "B3");
    CHECK(noteName(0) == "C-1");
    CHECK(noteName(127) == "G9");
}

TEST_CASE("sample_info_shows_rate_channels_and_length")
{
    CHECK(sampleInfo(44100.0, 1, 0.42) == juce::String::fromUTF8("44.1 kHz \xc2\xb7 mono \xc2\xb7 0.42 s"));
    CHECK(sampleInfo(48000.0, 2, 1.5) == juce::String::fromUTF8("48.0 kHz \xc2\xb7 stereo \xc2\xb7 1.50 s"));
    CHECK(sampleInfo(96000.0, 4, 2.0) == juce::String::fromUTF8("96.0 kHz \xc2\xb7 4 channels \xc2\xb7 2.00 s"));
}
