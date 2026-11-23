#include <beatrix/gui/SynthShapes.h>

#include <cmath>

namespace beatrix
{
namespace
{
constexpr float sustainWidth = 0.25F;
constexpr float stagesWidth = 1.0F - sustainWidth;
constexpr int cyclesShown = 4;
constexpr int pointsPerCycle = 64;
constexpr float waveHeight = 0.8F;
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
        // 0 at the start, 1 at a quarter, -1 at three quarters.
        return static_cast<float>(1.0 - (4.0 * std::abs(std::fmod(phase + 0.25, 1.0) - 0.5)));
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

juce::Point<float> mapToArea(juce::Point<float> normalised, juce::Rectangle<float> area)
{
    return {area.getX() + (normalised.x * area.getWidth()), area.getBottom() - (normalised.y * area.getHeight())};
}

std::vector<juce::Point<float>> waveformPoints(Waveform waveform, juce::Rectangle<float> area)
{
    constexpr int pointCount = cyclesShown * pointsPerCycle;
    std::vector<juce::Point<float>> points;
    for (int point = 0; point <= pointCount; ++point)
    {
        const double cycles = static_cast<double>(point) / pointsPerCycle;
        // The last point ends the last cycle instead of starting a new one.
        const double phase = point == pointCount ? 1.0 : cycles - std::floor(cycles);
        const float level = waveformLevel(waveform, phase) * waveHeight;
        const float x = static_cast<float>(point) / static_cast<float>(pointCount);
        points.push_back(mapToArea({x, (level + 1.0F) / 2.0F}, area));
    }
    return points;
}

juce::Path pathThrough(const std::vector<juce::Point<float>>& points)
{
    juce::Path path;
    path.startNewSubPath(points.front());
    for (const auto& point : points)
    {
        path.lineTo(point); // the first one adds nothing visible
    }
    return path;
}
} // namespace beatrix
