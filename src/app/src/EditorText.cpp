#include <beatrix/gui/EditorText.h>
#include <beatrix/model/InstrumentParams.h>

#include <array>
#include <cmath>
#include <cstddef>

namespace beatrix::editorText
{
namespace
{
constexpr float millisecondsPerSecond = 1000.0F;
constexpr float hertzPerKilohertz = 1000.0F;
constexpr double hertzPerKilohertzD = 1000.0;
constexpr float percentPerFraction = 100.0F;
constexpr int notesPerOctave = 12;

const juce::String separator = juce::String::fromUTF8(" \xc2\xb7 ");
} // namespace

juce::String gain(float decibels)
{
    if (decibels <= minGainDb)
    {
        return juce::String::fromUTF8("-\xe2\x88\x9e dB");
    }
    return (decibels > 0.0F ? "+" : "") + juce::String(decibels, 1) + " dB";
}

juce::String pitch(float semitones)
{
    const int whole = juce::roundToInt(semitones);
    return (whole > 0 ? "+" : "") + juce::String(whole) + " st";
}

juce::String duration(float milliseconds)
{
    if (milliseconds < millisecondsPerSecond)
    {
        return juce::String(juce::roundToInt(milliseconds)) + " ms";
    }
    return juce::String(milliseconds / millisecondsPerSecond, 2) + " s";
}

juce::String frequency(float hertz)
{
    if (hertz < hertzPerKilohertz)
    {
        return juce::String(juce::roundToInt(hertz)) + " Hz";
    }
    return juce::String(hertz / hertzPerKilohertz, 1) + " kHz";
}

juce::String percent(float fraction)
{
    return juce::String(juce::roundToInt(fraction * percentPerFraction)) + " %";
}

juce::String decimal(float value)
{
    return {value, 2};
}

juce::String noteName(int midiNote)
{
    static const std::array<const char*, notesPerOctave> names{"C",  "C#", "D",  "D#", "E",  "F",
                                                               "F#", "G",  "G#", "A",  "A#", "B"};
    const int octave = (midiNote / notesPerOctave) - 1;
    return juce::String(names.at(static_cast<std::size_t>(midiNote % notesPerOctave))) + juce::String(octave);
}

juce::String sampleInfo(double sampleRate, int channels, double seconds)
{
    juce::String layout;
    if (channels == 1)
    {
        layout = "mono";
    }
    else if (channels == 2)
    {
        layout = "stereo";
    }
    else
    {
        layout = juce::String(channels) + " channels";
    }
    return juce::String(sampleRate / hertzPerKilohertzD, 1) + " kHz" + separator + layout + separator +
           juce::String(seconds, 2) + " s";
}
} // namespace beatrix::editorText
