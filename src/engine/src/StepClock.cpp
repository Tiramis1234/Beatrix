#include <beatrix/engine/StepClock.h>

#include <cmath>
#include <cstddef>

namespace beatrix
{
namespace
{
constexpr double stepsPerBeat = 4.0; // 1/16 steps
constexpr double secondsPerMinute = 60.0;
} // namespace

void StepClock::prepare(double newSampleRate)
{
    sampleRate = newSampleRate;
    reset();
}

void StepClock::setTempo(double newBpm)
{
    bpm = newBpm;
}

void StepClock::reset()
{
    position = 0;
    nextStepStart = 0.0;
    nextStep = 0;
}

int StepClock::advance(int numSamples, std::span<StepEvent> events)
{
    const std::int64_t blockEnd = position + numSamples;
    int count = 0;
    // A step starts on the first sample at or after its exact start.
    for (auto start = static_cast<std::int64_t>(std::ceil(nextStepStart)); start < blockEnd;
         start = static_cast<std::int64_t>(std::ceil(nextStepStart)))
    {
        events[static_cast<std::size_t>(count)] = {static_cast<int>(start - position), nextStep};
        ++count;
        nextStepStart += stepLength();
        ++nextStep;
    }
    position = blockEnd;
    return count;
}

double StepClock::stepLength() const
{
    return sampleRate * secondsPerMinute / bpm / stepsPerBeat;
}
} // namespace beatrix
