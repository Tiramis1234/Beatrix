#include <beatrix/gui/SynthShapes.h>

#include <cmath>

namespace beatrix
{
namespace
{
constexpr float sustainWidth = 0.25F;
constexpr float stagesWidth = 1.0F - sustainWidth;

float triangleLevel(double phase)
{
    // Rises from 0 to 1 in the first quarter, falls to -1 by three quarters and comes back to 0.
    if (phase < 0.25)
    {
        return static_cast<float>(4.0 * phase);
    }
    if (phase < 0.75)
    {
        return static_cast<float>(2.0 - (4.0 * phase));
    }
    return static_cast<float>((4.0 * phase) - 4.0);
}
} // namespace

float waveformLevel(Waveform waveform, double phase)
{
    switch (waveform)
    {
    case Waveform::sine:
        return static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * phase));
    case Waveform::saw:
        return static_cast<float>((2.0 * phase) - 1.0);
    case Waveform::square:
        return phase < 0.5 ? 1.0F : -1.0F;
    case Waveform::triangle:
        return triangleLevel(phase);
    }
    return 0.0F; // GCOVR_EXCL_LINE: every Waveform is handled above
}

std::array<juce::Point<float>, 5> envelopePoints(const SynthParams& params)
{
    const float total = params.attackMs + params.decayMs + params.releaseMs;
    const float scale = total > 0.0F ? stagesWidth / total : 0.0F;
    const float attackEnd = params.attackMs * scale;
    const float decayEnd = attackEnd + (params.decayMs * scale);
    const float releaseStart = decayEnd + sustainWidth;
    const float releaseEnd = releaseStart + (params.releaseMs * scale);
    return {{{0.0F, 0.0F},
             {attackEnd, 1.0F},
             {decayEnd, params.sustain},
             {releaseStart, params.sustain},
             {releaseEnd, 0.0F}}};
}
} // namespace beatrix
