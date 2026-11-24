#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>

#include <memory>

namespace beatrix
{
// Creates the instrument the channel's type asks for: a SamplerInstrument with no sample loaded, or a
// SynthInstrument.
std::unique_ptr<Instrument> createInstrument(const Channel& channel);
} // namespace beatrix
