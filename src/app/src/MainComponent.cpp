#include <beatrix/gui/MainComponent.h>

namespace beatrix
{
MainComponent::MainComponent()
{
    addAndMakeVisible(transportBar_);
    addAndMakeVisible(channelRack_);
    addAndMakeVisible(mixerView_);
}

TransportBar& MainComponent::transportBar()
{
    return transportBar_;
}

ChannelRack& MainComponent::channelRack()
{
    return channelRack_;
}

MixerView& MainComponent::mixerView()
{
    return mixerView_;
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    const auto rowHeight = area.getHeight() / 3;

    transportBar_.setBounds(area.removeFromTop(rowHeight));
    channelRack_.setBounds(area.removeFromTop(rowHeight));
    mixerView_.setBounds(area);
}
} // namespace beatrix
