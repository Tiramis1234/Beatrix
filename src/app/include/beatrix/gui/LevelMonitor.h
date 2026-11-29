#pragma once

#include <beatrix/engine/Engine.h>
#include <beatrix/engine/PeakMeter.h>
#include <beatrix/model/Project.h>

#include <juce_events/juce_events.h>

#include <array>

namespace beatrix
{
// What the meters show after one poll: the peak of every channel and of the master since the previous poll, and
// whether the master has clipped since its clip was last reset.
struct Levels
{
    std::array<StereoPeak, Project::maxChannels> tracks{};
    StereoPeak master;
    bool masterClipped = false;
};

// The only reader of the engine's peaks. Reading a peak resets it, so two meters on the same track would steal values
// from each other; the monitor reads once and hands the same values to every listener (the mixer and the transport
// bar both show the master). It polls on the message thread at about 30 Hz.
class LevelMonitor final : private juce::Timer
{
public:
    class Listener
    {
    public:
        Listener() = default;
        Listener(const Listener&) = default;
        Listener(Listener&&) = default;
        Listener& operator=(const Listener&) = default;
        Listener& operator=(Listener&&) = default;
        virtual ~Listener() = default;
        virtual void levelsChanged(const Levels& levels) = 0;
    };

    explicit LevelMonitor(Engine& engine);
    ~LevelMonitor() override;

    LevelMonitor(const LevelMonitor&) = delete;
    LevelMonitor& operator=(const LevelMonitor&) = delete;
    LevelMonitor(LevelMonitor&&) = delete;
    LevelMonitor& operator=(LevelMonitor&&) = delete;

    void addListener(Listener* listener);
    void removeListener(Listener* listener);

    // Reads the engine once and tells every listener. The timer calls it; tests call it directly.
    void poll();
    // Clears the master's clip in the engine and tells the listeners at once, so every clip lamp goes dark together.
    void resetMasterClip();

private:
    void timerCallback() override;

    Engine* engine_;
    juce::ListenerList<Listener> listeners_;
};
} // namespace beatrix
