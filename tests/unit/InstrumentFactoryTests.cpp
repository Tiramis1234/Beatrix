#include <beatrix/engine/InstrumentFactory.h>
#include <beatrix/engine/SamplerInstrument.h>
#include <beatrix/engine/SynthInstrument.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("factory_creates_a_sampler_for_sampler_channels")
{
    beatrix::Channel channel;
    channel.setInstrument(beatrix::InstrumentType::sampler);

    const auto instrument = beatrix::createInstrument(channel);

    CHECK(dynamic_cast<beatrix::SamplerInstrument*>(instrument.get()) != nullptr);
}

TEST_CASE("factory_creates_a_new_instrument_on_every_call")
{
    const beatrix::Channel channel;

    const auto first = beatrix::createInstrument(channel);
    const auto second = beatrix::createInstrument(channel);

    CHECK(first != nullptr);
    CHECK(first != second);
}

TEST_CASE("factory_creates_a_synth_for_synth_channels")
{
    beatrix::Channel channel;
    channel.setInstrument(beatrix::InstrumentType::synth);

    const auto instrument = beatrix::createInstrument(channel);

    CHECK(dynamic_cast<beatrix::SynthInstrument*>(instrument.get()) != nullptr);
}
