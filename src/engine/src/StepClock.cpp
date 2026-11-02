#include <beatrix/engine/StepClock.h>

namespace beatrix
{
void StepClock::prepare(double)
{
}

void StepClock::setTempo(double)
{
}

void StepClock::reset()
{
}

int StepClock::advance(int numSamples, std::span<StepEvent> events)
{
    int count = 0;
    if (position == 0 && numSamples > 0)
    {
        events[0] = {0, 0};
        count = 1;
    }
    position += numSamples;
    return count;
}
} // namespace beatrix
