#pragma once

#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/gui/TransportBar.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class MainComponent final : public juce::Component
{
public:
    // The mockup is 1440x900; 1280x800 keeps the three areas usable at the smallest window size.
    static constexpr int minimumWidth = 1280;
    static constexpr int minimumHeight = 800;
    static constexpr int transportBarHeight = 72;

    MainComponent();

    TransportBar& transportBar();
    ChannelRack& channelRack();
    MixerView& mixerView();

    // The window applies this so it cannot be resized below the layout's minimum size.
    juce::ComponentBoundsConstrainer& boundsConstrainer();

    void resized() override;

private:
    TransportBar transportBar_;
    ChannelRack channelRack_;
    MixerView mixerView_;
    juce::ComponentBoundsConstrainer boundsConstrainer_;

    JUCE_LEAK_DETECTOR(MainComponent)
};
} // namespace beatrix
