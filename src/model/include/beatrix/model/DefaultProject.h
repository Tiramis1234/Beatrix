#pragma once

#include <beatrix/model/Project.h>

#include <juce_core/juce_core.h>

namespace beatrix
{
// The project a new session starts with: the channels of the mockup (Kick, Snare, Closed hat, Open hat, Clap, Bass,
// Lead, Perc). The drum channels are samplers that play the kit files in kitDirectory; Bass and Lead are synths.
Project createDefaultProject(const juce::File& kitDirectory);
} // namespace beatrix
