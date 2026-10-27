#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class TransportBar final : public juce::Component
{
public:
    TransportBar();

private:
    JUCE_LEAK_DETECTOR(TransportBar)
};
} // namespace beatrix
