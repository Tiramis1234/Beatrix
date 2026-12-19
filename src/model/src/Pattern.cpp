#include <beatrix/model/Pattern.h>

#include <cstddef>

namespace beatrix
{
namespace
{
bool isValidStep(int step)
{
    return step >= 0 && step < maxStepsPerPattern;
}
} // namespace

bool Pattern::isStepOn(int step) const
{
    return isValidStep(step) && steps.at(static_cast<std::size_t>(step));
}

void Pattern::setStep(int step, bool on)
{
    if (isValidStep(step))
    {
        steps.at(static_cast<std::size_t>(step)) = on;
    }
}

void Pattern::toggleStep(int step)
{
    if (isValidStep(step))
    {
        auto& value = steps.at(static_cast<std::size_t>(step));
        value = !value;
    }
}

void Pattern::clear()
{
    steps.fill(false);
}
} // namespace beatrix
