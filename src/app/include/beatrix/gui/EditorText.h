#pragma once

#include <juce_core/juce_core.h>

// How the instrument editor writes its values.
namespace beatrix::editorText
{
juce::String gain(float decibels);         // "-3.0 dB", "+6.0 dB"; minGainDb is silence, "-∞ dB"
juce::String pitch(float semitones);       // whole semitones, "+3 st", "0 st", "-12 st"
juce::String duration(float milliseconds); // "5 ms" below a second, "1.20 s" from there
juce::String frequency(float hertz);       // "440 Hz" below 1 kHz, "2.4 kHz" from there
juce::String percent(float fraction);      // 0.6 is "60 %"
juce::String decimal(float value);         // two decimals, "0.35"
juce::String noteName(int midiNote);       // 60 is "C4"
// "44.1 kHz · mono · 0.42 s"
juce::String sampleInfo(double sampleRate, int channels, double seconds);
} // namespace beatrix::editorText
