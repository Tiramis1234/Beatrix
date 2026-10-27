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
    MainComponent();

    TransportBar& transportBar();
    ChannelRack& channelRack();
    MixerView& mixerView();

    void resized() override;

private:
    TransportBar transportBar_;
    ChannelRack channelRack_;
    MixerView mixerView_;

    JUCE_LEAK_DETECTOR(MainComponent)
};
} // namespace beatrix
