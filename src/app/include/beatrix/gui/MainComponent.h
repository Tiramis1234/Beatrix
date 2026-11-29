#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/AudioHost.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/EngineTransport.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/gui/SampleManager.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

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
    [[nodiscard]] LevelMonitor& levelMonitor();
    TransportBar& transportBar();
    ChannelRack& channelRack();
    MixerView& mixerView();
    // The open instrument editor window of the channel, or null.
    [[nodiscard]] juce::DocumentWindow* instrumentEditorWindow(int channel);

    // The window applies this so it cannot be resized below the layout's minimum size.
    juce::ComponentBoundsConstrainer& boundsConstrainer();

    void resized() override;

private:
    void openInstrumentEditor(int channel); // brings an open editor to the front instead of opening another

    ProjectDocument document_;
    AudioHost audioHost_;
    SampleLoader sampleLoader_;
    SampleManager sampleManager_;
    EngineTransport engineTransport_;
    LevelMonitor levelMonitor_; // reads the engine's peaks for the meters; before the views that listen to it
    TransportBar transportBar_;
    ChannelRack channelRack_;
    MixerView mixerView_;
    juce::ComponentBoundsConstrainer boundsConstrainer_;
    // Declared last, so the editors are destroyed before the document and the transport they use.
    std::array<std::unique_ptr<juce::DocumentWindow>, Project::maxChannels> editorWindows_;

    JUCE_LEAK_DETECTOR(MainComponent)
};
} // namespace beatrix
