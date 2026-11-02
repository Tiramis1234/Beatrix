#pragma once

#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Pattern.h>

#include <juce_core/juce_core.h>

namespace beatrix
{
class Channel
{
public:
    Pattern& pattern()
    {
        return stepPattern;
    }

    [[nodiscard]] const Pattern& pattern() const
    {
        return stepPattern;
    }

    [[nodiscard]] const juce::String& name() const;
    bool setName(const juce::String& newName); // trims; returns false and keeps the old name if empty
    [[nodiscard]] InstrumentType instrument() const;
    void setInstrument(InstrumentType type);
    [[nodiscard]] const SamplerParams& sampler() const;
    void setSampler(const SamplerParams& params); // stores clamped(params)
    [[nodiscard]] const SynthParams& synth() const;
    void setSynth(const SynthParams& params); // stores clamped(params)

    bool operator==(const Channel&) const = default;
    // #56 adds the mixer track

private:
    Pattern stepPattern;
    juce::String channelName{"Channel 1"};
    InstrumentType instrumentType = InstrumentType::sampler;
    SamplerParams samplerParams;
    SynthParams synthParams;
};
} // namespace beatrix
