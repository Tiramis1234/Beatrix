#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/engine/StepClock.h>
#include <beatrix/model/Pattern.h>
#include <beatrix/model/Project.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <memory>

namespace beatrix
{
class Engine
{
public:
    void prepare(double sampleRate, int maximumBlockSize);
    void setProject(const Project& snapshot);
    void setInstrument(int channelIndex, std::unique_ptr<Instrument> instrument);
    void play();
    void stop();
    [[nodiscard]] bool isPlaying() const;
    [[nodiscard]] int playheadStep() const; // -1 when stopped
    void render(juce::AudioBuffer<float>& buffer, int numSamples);

private:
    void renderSegment(juce::AudioBuffer<float>& buffer, int start, int end);
    void updateInstruments();
    void startStep(int step);
    void releaseGates();

    double sampleRate = 44100.0; // the same defaults as StepClock, until prepare() is called
    int maximumBlockSize = 512;
    std::atomic<bool> playing{false};
    std::atomic<bool> restartRequested{false}; // set by stop(), handled at the start of the next render()
    std::atomic<int> playhead{-1};             // the step that started last; only meaningful while playing
    Project project;
    StepClock clock;
    std::array<std::unique_ptr<Instrument>, Project::maxChannels> instruments;
    std::array<bool, Project::maxChannels> gateOpen{}; // noteOn sent and noteOff not yet
    std::array<StepEvent, stepsPerPattern> events{};
};
} // namespace beatrix
