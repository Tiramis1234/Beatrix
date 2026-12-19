#pragma once

#include <array>

namespace beatrix
{
// The pattern stores this many steps; the project's step count (Project::stepCount) says how many of them play.
inline constexpr int maxStepsPerPattern = 64;
// The 16-step pattern the first versions had. Replaced by Project::stepCount in the next commits.
inline constexpr int stepsPerPattern = 16;

class Pattern
{
public:
    [[nodiscard]] bool isStepOn(int step) const; // false for out-of-range steps
    void setStep(int step, bool on);             // ignores out-of-range steps
    void toggleStep(int step);                   // ignores out-of-range steps
    void clear();                                // all steps off
    bool operator==(const Pattern&) const = default;

private:
    std::array<bool, maxStepsPerPattern> steps{};
};
} // namespace beatrix
