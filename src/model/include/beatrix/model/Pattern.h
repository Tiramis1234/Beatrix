#pragma once

#include <array>

namespace beatrix
{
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
    std::array<bool, stepsPerPattern> steps{};
};
} // namespace beatrix
