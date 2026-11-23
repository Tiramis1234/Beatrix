#pragma once

#include <beatrix/model/InstrumentParams.h>

#include <juce_graphics/juce_graphics.h>

#include <array>
#include <vector>

namespace beatrix
{
// The level (-1..1) of one cycle of the waveform at phase 0..1, as the synth editor draws it. Sine and triangle start
// at 0 and rise, the saw rises from -1, and the square is high for the first half.
float waveformLevel(Waveform waveform, double phase);

// The corners of the amp envelope the synth editor draws, x and y in 0..1 (y = 1 is the peak): the start, the end of
// the attack, the end of the decay, the start and the end of the release. Attack, decay and release share three
// quarters of the width by their length; the sustain holds the remaining quarter.
std::array<juce::Point<float>, 5> envelopePoints(const SynthParams& params);

// A point given in 0..1 of the area, with y = 0 at the bottom, in the coordinates of the area.
juce::Point<float> mapToArea(juce::Point<float> normalised, juce::Rectangle<float> area);

// Four cycles of the waveform from the left to the right edge of the area, 64 points a cycle plus the last one. The
// levels fill 80% of the height around the middle, so the peaks stay off the edges.
std::vector<juce::Point<float>> waveformPoints(Waveform waveform, juce::Rectangle<float> area);

// A path that starts at the first point and runs through the others in order.
juce::Path pathThrough(const std::vector<juce::Point<float>>& points);
} // namespace beatrix
