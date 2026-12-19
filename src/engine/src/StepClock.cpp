#include <beatrix/engine/StepClock.h>

#include <cmath>
#include <cstddef>

namespace beatrix
{
namespace
{
constexpr double stepsPerBeat = 4.0; // 1/16 steps
constexpr double secondsPerMinute = 60.0;
// Starts this close to a whole sample are rounding noise and start on that sample, not the next one.
constexpr double sampleTolerance = 1e-6;

// A step starts on the first sample at or after its exact start.
std::int64_t firstSampleAt(double exactStart)
{
    return static_cast<std::int64_t>(std::ceil(exactStart - sampleTolerance));
}
} // namespace

void StepClock::prepare(double newSampleRate)
{
    sampleRate = newSampleRate;
    reset();
}

void StepClock::setTempo(double newBpm)
{
    pendingBpm = newBpm;
}

void StepClock::setStepCount(int steps)
{
    stepCount = steps;
}

void StepClock::reset()
{
    position = 0;
    segmentStart = 0.0;
    segmentSteps = 0;
    nextStep = 0;
}

int StepClock::advance(int numSamples, std::span<StepEvent> events)
{
    const std::int64_t blockEnd = position + numSamples;
    int count = 0;
    for (double start = nextStepStart(); firstSampleAt(start) < blockEnd; start = nextStepStart())
    {
        if (nextStep >= stepCount)
        {
            nextStep = 0; // the pattern got shorter than the step that was next
        }
        if (static_cast<std::size_t>(count) < events.size())
        {
            events[static_cast<std::size_t>(count)] = {
                .sampleOffset = static_cast<int>(firstSampleAt(start) - position), .step = nextStep};
            ++count;
        }
        if (pendingBpm != bpm)
        {
            // The step that starts now is the first one with the new length.
            segmentStart = start;
            segmentSteps = 0;
            bpm = pendingBpm;
        }
        ++segmentSteps;
        nextStep = (nextStep + 1) % stepCount;
    }
    position = blockEnd;
    return count;
}

std::int64_t StepClock::samplesPerStep(double rate, double tempo)
{
    return firstSampleAt(stepLength(rate, tempo));
}

double StepClock::stepLength(double rate, double tempo)
{
    return rate * secondsPerMinute / tempo / stepsPerBeat;
}

double StepClock::nextStepStart() const
{
    // Multiplying instead of adding one step length per step keeps the rounding error from accumulating.
    return segmentStart + (static_cast<double>(segmentSteps) * stepLength(sampleRate, bpm));
}
} // namespace beatrix
