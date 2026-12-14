#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>

namespace beatrix
{
enum class InstrumentType : std::uint8_t
{
    sampler,
    synth
};

enum class Waveform : std::uint8_t
{
    sine,
    saw,
    square,
    triangle
};

inline constexpr float minGainDb = -60.0F; // treated as silence (−∞)
inline constexpr float maxGainDb = 6.0F;
inline constexpr float minPitchSemitones = -24.0F;
inline constexpr float maxPitchSemitones = 24.0F;

struct SamplerParams
{
    juce::String samplePath;
    float gainDb = 0.0F;
    float pitchSemitones = 0.0F; // the sample plays 2^(pitchSemitones / 12) times as fast
    bool operator==(const SamplerParams&) const = default;
};

struct SynthParams
{
    Waveform waveform = Waveform::saw;
    float attackMs = 5.0F;
    float decayMs = 200.0F;
    float sustain = 0.7F;
    float releaseMs = 100.0F;
    float cutoffHz = 5000.0F;
    float resonance = 0.2F;
    float gainDb = 0.0F;
    int note = 48; // MIDI, C3 (middle C = C4 = 60)
    bool operator==(const SynthParams&) const = default;
};

SamplerParams clamped(SamplerParams params);
SynthParams clamped(SynthParams params);
} // namespace beatrix
