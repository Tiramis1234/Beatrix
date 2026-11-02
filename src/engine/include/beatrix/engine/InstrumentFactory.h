#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>

#include <memory>

namespace beatrix
{
// Creates the instrument the channel's type asks for, with no sample loaded. Returns nullptr for a type without an
// instrument yet (the synth); the engine keeps such a channel silent.
std::unique_ptr<Instrument> createInstrument(const Channel& channel);
} // namespace beatrix
