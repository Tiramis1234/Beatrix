#pragma once

#include <beatrix/model/Project.h>

#include <cstdint>
#include <span>

namespace beatrix
{
struct StepEvent
{
    int sampleOffset; // within the block passed to advance()
    int step;         // 0 to the step count - 1
};

// A block may start this many steps at most; StepClock::advance drops the ones beyond the buffer it is given.
inline constexpr int maxStepEventsPerBlock = 16;

class StepClock
{
public:
    void prepare(double sampleRate);
    void setTempo(double bpm); // takes effect from the next step boundary
    void reset();              // the next block starts with step 0 at sample 0
    // The length of the loop, a value of Project::allowedStepCounts. Applies from the next step: a clock that is past
    // the new end starts the loop again.
    void setStepCount(int steps);
    // Advances by numSamples and writes the steps that start inside them; returns how many.
    // No allocation; events.size() >= maxStepEventsPerBlock is always enough.
    int advance(int numSamples, std::span<StepEvent> events);
    // The length of one step, rounded up to the sample where the next step starts (6000 at 120 BPM and 48 kHz).
    [[nodiscard]] static std::int64_t samplesPerStep(double rate, double tempo);

private:
    [[nodiscard]] static double stepLength(double rate, double tempo);
    [[nodiscard]] double nextStepStart() const;

    double sampleRate = 44100.0;
    double bpm = Project::defaultTempo;        // tempo of the current step
    double pendingBpm = Project::defaultTempo; // set by setTempo(), applied when the next step starts
    std::int64_t position = 0;                 // samples since reset()
    double segmentStart = 0.0;                 // exact sample where the current tempo started, since reset()
    std::int64_t segmentSteps = 0;             // steps started since segmentStart
    int stepCount = Project::defaultStepCount;
    int nextStep = 0;
};
} // namespace beatrix
