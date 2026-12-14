#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/AppCommands.h>
#include <beatrix/gui/AudioHost.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/EngineTransport.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/gui/SampleManager.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/gui/UnsavedChanges.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <optional>

namespace beatrix
{
// The main window's content. It is also the target of every command and the model of the menu bar (ADR-0050).
class MainComponent final : public juce::Component,
                            public juce::ApplicationCommandTarget,
                            public juce::MenuBarModel,
                            private ProjectDocument::Listener
{
public:
    // Large enough for the mockup layout, small enough for a 1366x768 screen and for 1920x1080 at 150% scaling.
    static constexpr int minimumWidth = 1024;
    static constexpr int minimumHeight = 640;
    static constexpr int transportBarHeight = 72;

    // Asks the user for the file to save to and calls chosen with it; an empty File means cancelled.
    using ProjectFileChooser = std::function<void(const std::function<void(const juce::File&)>& chosen)>;
    // Writes the content to the file; false when it could not be written.
    using ProjectFileWriter = std::function<bool(const juce::File&, const juce::String&)>;
    using SaveErrorHandler = std::function<void(const juce::File&)>;
    // The content of the file, or empty when it could not be read.
    using ProjectFileReader = std::function<std::optional<juce::String>(const juce::File&)>;
    using OpenErrorHandler = std::function<void(const juce::File&, const juce::String& error)>;
    using OpenWarningHandler = std::function<void(const juce::StringArray& warnings)>;

    using TitleHandler = std::function<void(const juce::String& title)>;
    using ProjectFactory = std::function<Project()>;

    MainComponent();
    ~MainComponent() override;

    MainComponent(const MainComponent&) = delete;
    MainComponent& operator=(const MainComponent&) = delete;
    MainComponent(MainComponent&&) = delete;
    MainComponent& operator=(MainComponent&&) = delete;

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
    // Ctrl+Shift+S; adds .btx when the chosen name has another or no extension. done, if given, gets whether the
    // project was written: false for a cancelled dialog or a failed write. Without a chooser it is never called.
    void saveProjectAs(const std::function<void(bool saved)>& done = {});
    // Open does nothing until a chooser and a reader are set.
    void setProjectOpenChooser(ProjectFileChooser chooser);
    void setProjectFileReader(ProjectFileReader reader);
    void setOpenErrorHandler(OpenErrorHandler handler);
    void setOpenWarningHandler(OpenWarningHandler handler);
    // Ctrl+O. Replaces the project with the chosen file's; a file that cannot be loaded changes nothing.
    void openProject();

    // The one command manager. Its key mappings listen on this component and on every instrument editor window, so the
    // shortcuts work whichever of them has the focus.
    [[nodiscard]] juce::ApplicationCommandManager& commandManager();
    // File > New (Ctrl+N) asks about unsaved changes and loads the factory's project, untitled. Without a factory New
    // does nothing; Main.cpp gives createDefaultProject over the shipped kit.
    void setNewProjectFactory(const ProjectFactory& factory);
    void setExportHandler(const std::function<void()>& handler);        // File > Export WAV (Ctrl+E)
    void setAudioSettingsHandler(const std::function<void()>& handler); // File > Audio settings
    void setQuitHandler(const std::function<void()>& handler);          // File > Quit

    // juce::ApplicationCommandTarget
    juce::ApplicationCommandTarget* getNextCommandTarget() override;
    void getAllCommands(juce::Array<juce::CommandID>& commands) override;
    void getCommandInfo(juce::CommandID commandID, juce::ApplicationCommandInfo& result) override;
    bool perform(const InvocationInfo& info) override;

    // juce::MenuBarModel: File, Edit, View and Help (the last three get their items in their own issues)
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName) override;
    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

    // Asks what to do with unsaved changes before Open and before closing (ADR-0049). Without one they are dropped.
    void setUnsavedPrompt(UnsavedPrompt prompt);
    // Called now and whenever the project becomes modified or saved, with windowTitle(isModified()).
    void setTitleHandler(TitleHandler handler);
    // Calls close once unsaved changes are saved or discarded; does nothing when the user cancels.
    void requestClose(const std::function<void()>& close);

private:
    void openInstrumentEditor(int channel); // brings an open editor to the front instead of opening another
    // Writes the project and makes file the current one; on failure reports it and keeps the previous file.
    bool writeProjectTo(const juce::File& file);
    void openProjectFrom(const juce::File& file);
    void reportOpenError(const juce::File& file, const juce::String& error);
    void chooseProjectToOpen();
    void newProject();
    // Closes the editors, shows the project and reloads its samples; file is the project's file, or empty.
    void useProject(Project&& project, const juce::File& file);
    static void callIfSet(const std::function<void()>& handler);
    // Saves to projectFile(), or through Save As for an untitled project, and tells done whether it was written.
    void saveThen(const std::function<void(bool saved)>& done);
    void confirmUnsaved(const std::function<void()>& proceed); // asks first when the project is modified
    void projectChanged(const Project& project) override;
    void modifiedChanged(bool modified) override;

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
    ProjectFileChooser projectOpenChooser_;
    ProjectFileReader projectFileReader_;
    OpenErrorHandler openErrorHandler_;
    OpenWarningHandler openWarningHandler_;
    juce::File projectFile_;
    UnsavedPrompt unsavedPrompt_;
    TitleHandler titleHandler_;
    ProjectFactory newProjectFactory_;
    std::function<void()> exportHandler_;
    std::function<void()> audioSettingsHandler_;
    std::function<void()> quitHandler_;
    juce::ApplicationCommandManager commandManager_; // before the editor windows, whose key listener it owns
    juce::TooltipWindow tooltipWindow_{this};        // shows the tooltips of the window's components
    // Declared last, so the editors are destroyed before the document and the transport they use.
    std::array<std::unique_ptr<juce::DocumentWindow>, Project::maxChannels> editorWindows_;

    JUCE_LEAK_DETECTOR(MainComponent)
};
} // namespace beatrix
