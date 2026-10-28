#include <beatrix/model/Pattern.h>

namespace beatrix
{
namespace
{
bool isValidStep(int step)
{
    return step >= 0 && step < stepsPerPattern;
}
} // namespace

bool Pattern::isStepOn(int step) const
{
    return isValidStep(step) && steps[static_cast<size_t>(step)];
}

void Pattern::setStep(int step, bool on)
{
    if (isValidStep(step))
        steps[static_cast<size_t>(step)] = on;
}

void Pattern::toggleStep(int step)
{
    if (isValidStep(step))
        steps[static_cast<size_t>(step)] = !steps[static_cast<size_t>(step)];
}
} // namespace beatrix
