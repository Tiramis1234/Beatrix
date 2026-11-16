#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
inline constexpr int stepsPerGroup = 4;

// One step of one channel in the channel rack. It is a button, so a click can toggle the step.
class StepCell final : public juce::Button
{
public:
    explicit StepCell(int step);

    void setStepOn(bool on); // repaints only when the state changes; never writes the model
    [[nodiscard]] bool isStepOn() const;

    void setPlayhead(bool playing); // highlights the playing column; repaints only when the flag changes
    [[nodiscard]] bool isPlayhead() const;

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

private:
    [[nodiscard]] juce::Colour backgroundColour() const;
    [[nodiscard]] juce::Colour inactiveColour() const;

    int step_;
    bool playhead_ = false;

    JUCE_LEAK_DETECTOR(StepCell)
};
} // namespace beatrix
