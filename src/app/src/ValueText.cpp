#include <beatrix/gui/ValueText.h>
#include <beatrix/model/InstrumentParams.h>

#include <array>
#include <cstddef>

namespace beatrix
{
namespace
{
constexpr int millisecondsPerSecond = 1000;
constexpr int hertzPerKilohertz = 1000;
constexpr int percent = 100;
constexpr int notesPerOctave = 12;
constexpr std::array<const char*, notesPerOctave> noteNames{"C",  "C#", "D",  "D#", "E",  "F",
                                                            "F#", "G",  "G#", "A",  "A#", "B"};
} // namespace

juce::String decibelText(double decibels)
{
    if (decibels <= minGainDb)
    {
        return {juce::CharPointer_UTF8("-\xe2\x88\x9e dB")}; // minus infinity
    }
    return juce::String(decibels, 1) + " dB";
}

juce::String durationText(double milliseconds)
{
    const int rounded = juce::roundToInt(milliseconds);
    if (rounded < millisecondsPerSecond)
    {
        return juce::String(rounded) + " ms";
    }
    return juce::String(milliseconds / millisecondsPerSecond, 2) + " s";
}

juce::String percentText(double fraction)
{
    return juce::String(juce::roundToInt(fraction * percent)) + " %";
}

juce::String frequencyText(double hertz)
{
    const int rounded = juce::roundToInt(hertz);
    if (rounded < hertzPerKilohertz)
    {
        return juce::String(rounded) + " Hz";
    }
    return juce::String(hertz / hertzPerKilohertz, 1) + " kHz";
}

juce::String noteName(int midiNote)
{
    const auto name = noteNames.at(static_cast<std::size_t>(midiNote % notesPerOctave));
    return juce::String(name) + juce::String((midiNote / notesPerOctave) - 1);
}
} // namespace beatrix
