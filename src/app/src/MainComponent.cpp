#include <beatrix/gui/MainComponent.h>

namespace beatrix
{
namespace
{
// The mockup's 450 px channel rack and 380 px mixer split the height that is left below the transport bar.
constexpr int channelRackWeight = 450;
constexpr int mixerWeight = 380;
} // namespace

MainComponent::MainComponent(ProjectDocument& document, Transport& transport)
    : transportBar_(document, transport), mixerView_(document)
{
    boundsConstrainer_.setMinimumSize(minimumWidth, minimumHeight);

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

juce::ComponentBoundsConstrainer& MainComponent::boundsConstrainer()
{
    return boundsConstrainer_;
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    transportBar_.setBounds(area.removeFromTop(transportBarHeight));

    const auto channelRackHeight = area.getHeight() * channelRackWeight / (channelRackWeight + mixerWeight);
    channelRack_.setBounds(area.removeFromTop(channelRackHeight));
    mixerView_.setBounds(area);
}
} // namespace beatrix
