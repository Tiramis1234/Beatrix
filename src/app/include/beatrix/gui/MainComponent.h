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
#include <functional>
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

    // Asks the user for the file to save to and calls chosen with it; an empty File means cancelled.
    using ProjectFileChooser = std::function<void(std::function<void(const juce::File&)> chosen)>;
    // Writes the content to the file; false when it could not be written.
    using ProjectFileWriter = std::function<bool(const juce::File&, const juce::String&)>;
    using SaveErrorHandler = std::function<void(const juce::File&)>;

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

    // Save does nothing until a chooser and a writer are set (Main.cpp sets the real ones).
    void setProjectFileChooser(ProjectFileChooser chooser);
    void setProjectFileWriter(ProjectFileWriter writer);
    void setSaveErrorHandler(SaveErrorHandler handler);
    [[nodiscard]] const juce::File& projectFile() const; // empty until the project is saved
    // Ctrl+S. Writes to projectFile() and returns true when it was written. An untitled project starts Save As and
    // returns false, because the dialog answers later.
    bool saveProject();
    void saveProjectAs(); // Ctrl+Shift+S; adds .btx when the chosen name has another or no extension
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void openInstrumentEditor(int channel); // brings an open editor to the front instead of opening another
    // Writes the project and makes file the current one; on failure reports it and keeps the previous file.
    bool writeProjectTo(const juce::File& file);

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
    ProjectFileChooser projectFileChooser_;
    ProjectFileWriter projectFileWriter_;
    SaveErrorHandler saveErrorHandler_;
    juce::File projectFile_;
    juce::TooltipWindow tooltipWindow_{this}; // shows the tooltips of the window's components
    // Declared last, so the editors are destroyed before the document and the transport they use.
    std::array<std::unique_ptr<juce::DocumentWindow>, Project::maxChannels> editorWindows_;

    JUCE_LEAK_DETECTOR(MainComponent)
};
} // namespace beatrix
