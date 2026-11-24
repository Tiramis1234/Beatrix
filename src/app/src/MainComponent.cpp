#include <beatrix/gui/MainComponent.h>

#include <juce_core/juce_core.h>

#include <memory>

namespace beatrix
{
namespace
{
// The mockup's 450 px channel rack and 380 px mixer split the height that is left below the transport bar.
constexpr int channelRackWeight = 450;
constexpr int mixerWeight = 380;

std::unique_ptr<juce::InputStream> openFile(const juce::String& path)
{
    return juce::File(path).createInputStream();
}

// There is no place in the GUI for errors yet, so a sample that cannot be loaded is only logged.
void logLoadError(int channelIndex, const juce::String& error)
{
    juce::Logger::writeToLog("Cannot load the sample of channel " + juce::String(channelIndex + 1) + ": " + error);
}
} // namespace

MainComponent::MainComponent()
    : audioHost_(document_), sampleLoader_([](const juce::String& path) { return openFile(path); }),
      sampleManager_(document_, audioHost_, sampleLoader_), engineTransport_(audioHost_.engine()),
      transportBar_(document_, engineTransport_), channelRack_(document_, engineTransport_), mixerView_(document_),
      instrumentEditors_(document_, engineTransport_)
{
    sampleManager_.setLoadErrorHandler(logLoadError);
    channelRack_.setInstrumentTagHandler([this](int channel) { instrumentEditors_.open(channel); });
    boundsConstrainer_.setMinimumSize(minimumWidth, minimumHeight);

    addAndMakeVisible(transportBar_);
    addAndMakeVisible(channelRack_);
    addAndMakeVisible(mixerView_);
}

ProjectDocument& MainComponent::document()
{
    return document_;
}

AudioHost& MainComponent::audioHost()
{
    return audioHost_;
}

SampleManager& MainComponent::sampleManager()
{
    return sampleManager_;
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

InstrumentEditorWindows& MainComponent::instrumentEditors()
{
    return instrumentEditors_;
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
