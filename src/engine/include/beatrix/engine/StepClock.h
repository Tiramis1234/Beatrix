#pragma once

#include <beatrix/model/Project.h>

#include <cstdint>
#include <span>

namespace beatrix
{
struct StepEvent
{
    int sampleOffset; // within the block passed to advance()
    int step;         // 0..15
};

class StepClock
{
public:
    void prepare(double sampleRate);
    void setTempo(double bpm); // takes effect from the next step boundary
    void reset();              // the next block starts with step 0 at sample 0
    // Advances by numSamples and writes the steps that start inside them; returns how many.
    // No allocation; events.size() >= 16 is always enough.
    int advance(int numSamples, std::span<StepEvent> events);
    // The exact length of one step at the given tempo and the prepared sample rate, in samples.
    [[nodiscard]] double stepLength(double tempo) const;

private:
    [[nodiscard]] double nextStepStart() const;

    double sampleRate = 44100.0;
    double bpm = Project::defaultTempo;        // tempo of the current step
    double pendingBpm = Project::defaultTempo; // set by setTempo(), applied when the next step starts
    std::int64_t position = 0;                 // samples since reset()
    double segmentStart = 0.0;                 // exact sample where the current tempo started, since reset()
    std::int64_t segmentSteps = 0;             // steps started since segmentStart
    int nextStep = 0;
};
} // namespace beatrix
