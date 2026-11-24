#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/AudioHost.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/EngineTransport.h>
#include <beatrix/gui/InstrumentEditorWindows.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/gui/SampleManager.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class MainComponent final : public juce::Component
{
public:
    // Large enough for the mockup layout, small enough for a 1366x768 screen and for 1920x1080 at 150% scaling.
    static constexpr int minimumWidth = 1024;
    static constexpr int minimumHeight = 640;
    static constexpr int transportBarHeight = 72;

    MainComponent();

    [[nodiscard]] ProjectDocument& document();
    [[nodiscard]] AudioHost& audioHost();
    [[nodiscard]] SampleManager& sampleManager();
    TransportBar& transportBar();
    ChannelRack& channelRack();
    MixerView& mixerView();
    [[nodiscard]] InstrumentEditorWindows& instrumentEditors(); // opened by the rack's instrument tags

    // The window applies this so it cannot be resized below the layout's minimum size.
    juce::ComponentBoundsConstrainer& boundsConstrainer();

    void resized() override;

private:
    ProjectDocument document_;
    AudioHost audioHost_;
    SampleLoader sampleLoader_;
    SampleManager sampleManager_;
    EngineTransport engineTransport_;
    TransportBar transportBar_;
    ChannelRack channelRack_;
    MixerView mixerView_;
    InstrumentEditorWindows instrumentEditors_; // after the document and the transport, so it is destroyed first
    juce::ComponentBoundsConstrainer boundsConstrainer_;

    JUCE_LEAK_DETECTOR(MainComponent)
};
} // namespace beatrix
