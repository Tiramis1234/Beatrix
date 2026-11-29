#include <beatrix/gui/LevelMonitor.h>

#include <cstddef>

namespace beatrix
{
namespace
{
constexpr int pollRateHz = 30;
} // namespace

LevelMonitor::LevelMonitor(Engine& engine) : engine_(&engine)
{
    startTimerHz(pollRateHz);
}

LevelMonitor::~LevelMonitor()
{
    stopTimer();
}

void LevelMonitor::addListener(Listener* listener)
{
    listeners_.add(listener);
}

void LevelMonitor::removeListener(Listener* listener)
{
    listeners_.remove(listener);
}

void LevelMonitor::poll()
{
    Levels levels;
    for (int channel = 0; channel < Project::maxChannels; ++channel)
    {
        levels.tracks.at(static_cast<std::size_t>(channel)) = engine_->trackPeak(channel);
    }
    levels.master = engine_->masterPeak();
    levels.masterClipped = engine_->masterClipped();
    listeners_.call([&levels](Listener& listener) { listener.levelsChanged(levels); });
}

void LevelMonitor::resetMasterClip()
{
    engine_->resetMasterClip();
    poll();
}

void LevelMonitor::timerCallback()
{
    poll();
}
} // namespace beatrix
