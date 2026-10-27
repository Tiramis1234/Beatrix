#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class MixerView final : public juce::Component
{
public:
    MixerView();

private:
    JUCE_LEAK_DETECTOR(MixerView)
};
} // namespace beatrix
