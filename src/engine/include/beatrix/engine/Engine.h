#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Project.h>

#include <juce_audio_basics/juce_audio_basics.h>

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
    std::atomic<bool> playing{false};
};
} // namespace beatrix
