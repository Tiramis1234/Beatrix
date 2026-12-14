#include <beatrix/model/InstrumentParams.h>

#include <algorithm>

namespace beatrix
{
SamplerParams clamped(SamplerParams params)
{
    params.gainDb = std::clamp(params.gainDb, minGainDb, maxGainDb);
    params.pitchSemitones = std::clamp(params.pitchSemitones, minPitchSemitones, maxPitchSemitones);
    return params;
}

SynthParams clamped(SynthParams params)
{
    params.attackMs = std::clamp(params.attackMs, 0.0F, 2000.0F);
    params.decayMs = std::clamp(params.decayMs, 0.0F, 5000.0F);
    params.sustain = std::clamp(params.sustain, 0.0F, 1.0F);
    params.releaseMs = std::clamp(params.releaseMs, 0.0F, 5000.0F);
    params.cutoffHz = std::clamp(params.cutoffHz, 20.0F, 20000.0F);
    params.resonance = std::clamp(params.resonance, 0.0F, 1.0F);
    params.gainDb = std::clamp(params.gainDb, minGainDb, maxGainDb);
    params.note = std::clamp(params.note, 0, 127);
    return params;
}
} // namespace beatrix
