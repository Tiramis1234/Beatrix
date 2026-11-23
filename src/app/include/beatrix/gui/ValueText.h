#pragma once

#include <juce_core/juce_core.h>

namespace beatrix
{
// How the GUI writes parameter values. minGainDb and below is "-∞ dB", the rest one decimal: "-3.0 dB".
juce::String decibelText(double decibels);
} // namespace beatrix
