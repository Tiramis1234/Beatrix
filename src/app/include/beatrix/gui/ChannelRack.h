#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class ChannelRack final : public juce::Component
{
public:
    ChannelRack();

private:
    JUCE_LEAK_DETECTOR(ChannelRack)
};
} // namespace beatrix
