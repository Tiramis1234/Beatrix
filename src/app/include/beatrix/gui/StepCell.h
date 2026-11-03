#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
// One step of one channel in the channel rack. It is a button, so a click can toggle the step.
class StepCell final : public juce::Button
{
public:
    StepCell();

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

private:
    JUCE_LEAK_DETECTOR(StepCell)
};
} // namespace beatrix
