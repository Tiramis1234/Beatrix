#pragma once

#include <juce_core/juce_core.h>

namespace beatrix
{
// How the GUI writes parameter values. minGainDb and below is "-∞ dB", the rest one decimal: "-3.0 dB".
juce::String decibelText(double decibels);
// "180 ms" below one second, "1.50 s" from there.
juce::String durationText(double milliseconds);
// A fraction 0..1 in whole percent: "60 %".
juce::String percentText(double fraction);
// "440 Hz" below 1 kHz, "2.4 kHz" from there.
juce::String frequencyText(double hertz);
// The MIDI note's name with middle C (60) as C4: 48 is "C3", 61 is "C#4".
juce::String noteName(int midiNote);
} // namespace beatrix
