#pragma once

#include <beatrix/model/InstrumentParams.h>

#include <juce_graphics/juce_graphics.h>

#include <array>

namespace beatrix
{
// The level (-1..1) of one cycle of the waveform at phase 0..1, as the synth editor draws it. Sine and triangle start
// at 0 and rise, the saw rises from -1, and the square is high for the first half.
float waveformLevel(Waveform waveform, double phase);

// The corners of the amp envelope the synth editor draws, x and y in 0..1 (y = 1 is the peak): the start, the end of
// the attack, the end of the decay, the start and the end of the release. Attack, decay and release share three
// quarters of the width by their length; the sustain holds the remaining quarter.
std::array<juce::Point<float>, 5> envelopePoints(const SynthParams& params);
} // namespace beatrix
