#include <beatrix/engine/InstrumentFactory.h>

#include <beatrix/engine/SamplerInstrument.h>
#include <beatrix/model/InstrumentParams.h>

#include <memory>

namespace beatrix
{
std::unique_ptr<Instrument> createInstrument(const Channel& channel)
{
    if (channel.instrument() == InstrumentType::sampler)
    {
        return std::make_unique<SamplerInstrument>();
    }
    return nullptr; // the synth arrives with its own issue
}
} // namespace beatrix
