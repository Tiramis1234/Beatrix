#include <beatrix/engine/WindowTitle.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/ProjectFile.h>

#include <juce_core/juce_core.h>

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>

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

constexpr const char* projectFileExtension = "btx";
const juce::StringArray menuNames{"File", "Edit", "View", "Help"};

constexpr int editorWidth = 920;
constexpr int editorHeight = 680;

// A window around one channel's instrument editor; closing it calls onClose, which destroys it.
class EditorWindow final : public juce::DocumentWindow
{
public:
    EditorWindow(const juce::String& name, std::function<void()> close)
        : juce::DocumentWindow(name, colours::panel, juce::DocumentWindow::closeButton), onClose(std::move(close))
    {
        setUsingNativeTitleBar(true);
    }

    void closeButtonPressed() override
    {
        onClose(); // destroys this window, so nothing may follow
    }

private:
    std::function<void()> onClose;

    JUCE_LEAK_DETECTOR(EditorWindow)
};

// There is no place in the GUI for errors yet, so a sample that cannot be loaded is only logged.
void logLoadError(int channelIndex, const juce::String& error)
{
    juce::Logger::writeToLog("Cannot load the sample of channel " + juce::String(channelIndex + 1) + ": " + error);
}
} // namespace

MainComponent::MainComponent()
    : audioHost_(document_), sampleLoader_([](const juce::String& path) { return openFile(path); }),
      sampleManager_(document_, audioHost_, sampleLoader_), engineTransport_(audioHost_.engine()),
      levelMonitor_(audioHost_.engine()), transportBar_(document_, engineTransport_),
      channelRack_(document_, engineTransport_), mixerView_(document_)
{
    transportBar_.setLevelMonitor(levelMonitor_);
    mixerView_.setLevelMonitor(levelMonitor_);
    sampleManager_.setLoadErrorHandler(logLoadError);
    audioHost_.setSampleRateChangeHandler([this](double /*newSampleRate*/) { sampleManager_.reloadAll(); });
    channelRack_.setInstrumentTagHandler([this](int channel) { openInstrumentEditor(channel); });
    boundsConstrainer_.setMinimumSize(minimumWidth, minimumHeight);
    // Keys the focused child does not use (Ctrl+O, Ctrl+S, Ctrl+Shift+S) come up to here.
    setWantsKeyboardFocus(true);

    addAndMakeVisible(transportBar_);
    addAndMakeVisible(channelRack_);
    addAndMakeVisible(mixerView_);
    document_.addListener(this);

    commandManager_.registerAllCommandsForTarget(this);
    commandManager_.setFirstCommandTarget(this);
    addKeyListener(commandManager_.getKeyMappings());
    setApplicationCommandManagerToWatch(&commandManager_);
}

MainComponent::~MainComponent()
{
    setApplicationCommandManagerToWatch(nullptr);
    removeKeyListener(commandManager_.getKeyMappings());
    commandManager_.setFirstCommandTarget(nullptr);
    document_.removeListener(this);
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

LevelMonitor& MainComponent::levelMonitor()
{
    return levelMonitor_;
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

juce::DocumentWindow* MainComponent::instrumentEditorWindow(int channel)
{
    return editorWindows_.at(static_cast<std::size_t>(channel)).get();
}

void MainComponent::openInstrumentEditor(int channel)
{
    auto& window = editorWindows_.at(static_cast<std::size_t>(channel));
    if (window == nullptr)
    {
        window =
            std::make_unique<EditorWindow>(document_.project().channel(channel).name(), [&window] { window.reset(); });
        auto editor = std::make_unique<InstrumentEditor>(document_, channel, engineTransport_);
        editor->setSize(editorWidth, editorHeight);
        window->setContentOwned(editor.release(), true);
        window->addKeyListener(commandManager_.getKeyMappings()); // the shortcuts work in the editor too
        window->centreWithSize(window->getWidth(), window->getHeight());
        window->setVisible(true);
    }
    window->toFront(true);
}

juce::ComponentBoundsConstrainer& MainComponent::boundsConstrainer()
{
    return boundsConstrainer_;
}

void MainComponent::setProjectFileChooser(ProjectFileChooser chooser)
{
    projectFileChooser_ = std::move(chooser);
}

void MainComponent::setProjectFileWriter(ProjectFileWriter writer)
{
    projectFileWriter_ = std::move(writer);
}

void MainComponent::setSaveErrorHandler(SaveErrorHandler handler)
{
    saveErrorHandler_ = std::move(handler);
}

const juce::File& MainComponent::projectFile() const
{
    return projectFile_;
}

bool MainComponent::saveProject()
{
    if (projectFile_ == juce::File())
    {
        saveProjectAs();
        return false;
    }
    return writeProjectTo(projectFile_);
}

void MainComponent::saveProjectAs(const std::function<void(bool saved)>& done)
{
    if (!projectFileChooser_)
    {
        return; // no dialog, so nothing is written and done is never called
    }
    // Safe if the dialog answers after this component is gone.
    const std::function<void(const juce::File&)> chosen =
        [safeThis = juce::Component::SafePointer<MainComponent>(this), done](const juce::File& file)
    {
        const bool saved = safeThis != nullptr && file != juce::File() &&
                           safeThis->writeProjectTo(file.withFileExtension(projectFileExtension));
        if (done)
        {
            done(saved);
        }
    };
    projectFileChooser_(chosen);
}

void MainComponent::saveThen(const std::function<void(bool saved)>& done)
{
    if (projectFile_ == juce::File())
    {
        saveProjectAs(done);
        return;
    }
    done(writeProjectTo(projectFile_));
}

bool MainComponent::writeProjectTo(const juce::File& file)
{
    if (!projectFileWriter_ || !projectFileWriter_(file, saveProjectJson(document_.project(), file)))
    {
        if (saveErrorHandler_)
        {
            saveErrorHandler_(file);
        }
        return false;
    }
    projectFile_ = file;
    transportBar_.setProjectFileName(file);
    document_.markSaved();
    return true;
}

void MainComponent::setProjectOpenChooser(ProjectFileChooser chooser)
{
    projectOpenChooser_ = std::move(chooser);
}

void MainComponent::setProjectFileReader(ProjectFileReader reader)
{
    projectFileReader_ = std::move(reader);
}

void MainComponent::setOpenErrorHandler(OpenErrorHandler handler)
{
    openErrorHandler_ = std::move(handler);
}

void MainComponent::setOpenWarningHandler(OpenWarningHandler handler)
{
    openWarningHandler_ = std::move(handler);
}

void MainComponent::openProject()
{
    if (!projectOpenChooser_)
    {
        return;
    }
    const juce::Component::SafePointer<MainComponent> safeThis(this);
    const std::function<void()> choose = [safeThis]
    {
        if (safeThis != nullptr)
        {
            safeThis->chooseProjectToOpen();
        }
    };
    confirmUnsaved(choose);
}

void MainComponent::chooseProjectToOpen()
{
    // Safe if the dialog answers after this component is gone.
    projectOpenChooser_(
        [safeThis = juce::Component::SafePointer<MainComponent>(this)](const juce::File& chosen)
        {
            if (safeThis != nullptr && chosen != juce::File())
            {
                safeThis->openProjectFrom(chosen);
            }
        });
}

void MainComponent::openProjectFrom(const juce::File& file)
{
    const auto json = projectFileReader_ ? projectFileReader_(file) : std::nullopt;
    if (!json)
    {
        reportOpenError(file, "The file cannot be read");
        return;
    }

    auto loaded = loadProjectJson(*json, file, [](const juce::File& sample) { return sample.existsAsFile(); });
    if (!loaded.project)
    {
        reportOpenError(file, loaded.error);
        return;
    }

    useProject(std::move(*loaded.project), file);

    if (!loaded.warnings.isEmpty() && openWarningHandler_)
    {
        openWarningHandler_(loaded.warnings);
    }
}

void MainComponent::reportOpenError(const juce::File& file, const juce::String& error)
{
    if (openErrorHandler_)
    {
        openErrorHandler_(file, error);
    }
}

void MainComponent::useProject(Project&& project, const juce::File& file)
{
    // The editors belong to channels of the old project.
    for (auto& window : editorWindows_)
    {
        window.reset();
    }
    document_.replace(std::move(project));
    // A path the old project also had would otherwise keep the audio read before.
    sampleManager_.reloadAll();
    projectFile_ = file;
    transportBar_.setProjectFileName(file);
}

void MainComponent::newProject()
{
    if (!newProjectFactory_)
    {
        return;
    }
    const juce::Component::SafePointer<MainComponent> safeThis(this);
    const std::function<void()> start = [safeThis]
    {
        if (safeThis != nullptr)
        {
            const juce::File untitled;
            safeThis->useProject(safeThis->newProjectFactory_(), untitled);
        }
    };
    confirmUnsaved(start);
}

juce::ApplicationCommandManager& MainComponent::commandManager()
{
    return commandManager_;
}

void MainComponent::setNewProjectFactory(const ProjectFactory& factory)
{
    newProjectFactory_ = factory;
}

void MainComponent::setExportHandler(const std::function<void()>& handler)
{
    exportHandler_ = handler;
}

void MainComponent::setAudioSettingsHandler(const std::function<void()>& handler)
{
    audioSettingsHandler_ = handler;
}

void MainComponent::setQuitHandler(const std::function<void()>& handler)
{
    quitHandler_ = handler;
}

void MainComponent::callIfSet(const std::function<void()>& handler)
{
    if (handler)
    {
        handler();
    }
}

juce::ApplicationCommandTarget* MainComponent::getNextCommandTarget()
{
    return nullptr;
}

void MainComponent::getAllCommands(juce::Array<juce::CommandID>& commands)
{
    commands.addArray(fileCommands());
}

void MainComponent::getCommandInfo(juce::CommandID commandID, juce::ApplicationCommandInfo& result)
{
    describeFileCommand(commandID, result);
}

bool MainComponent::perform(const InvocationInfo& info)
{
    switch (info.commandID)
    {
    case CommandId::newProject:
        newProject();
        return true;
    case CommandId::openProject:
        openProject();
        return true;
    case CommandId::saveProject:
        saveProject();
        return true;
    case CommandId::saveProjectAs:
        saveProjectAs();
        return true;
    case CommandId::exportWav:
        callIfSet(exportHandler_);
        return true;
    case CommandId::audioSettings:
        callIfSet(audioSettingsHandler_);
        return true;
    case CommandId::quit:
        callIfSet(quitHandler_);
        return true;
    default:
        return false;
    }
}

juce::StringArray MainComponent::getMenuBarNames()
{
    return menuNames;
}

juce::PopupMenu MainComponent::getMenuForIndex(int topLevelMenuIndex, const juce::String& /*menuName*/)
{
    juce::PopupMenu menu;
    if (topLevelMenuIndex != 0)
    {
        return menu; // Edit, View and Help get their items in their own issues
    }
    menu.addCommandItem(&commandManager_, CommandId::newProject);
    menu.addCommandItem(&commandManager_, CommandId::openProject);
    menu.addCommandItem(&commandManager_, CommandId::saveProject);
    menu.addCommandItem(&commandManager_, CommandId::saveProjectAs);
    menu.addSeparator();
    menu.addCommandItem(&commandManager_, CommandId::exportWav);
    menu.addCommandItem(&commandManager_, CommandId::audioSettings);
    menu.addSeparator();
    menu.addCommandItem(&commandManager_, CommandId::quit);
    return menu;
}

void MainComponent::menuItemSelected(int /*menuItemID*/, int /*topLevelMenuIndex*/)
{
    // Every item is a command item, which the command manager invokes itself.
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    transportBar_.setBounds(area.removeFromTop(transportBarHeight));

    const auto channelRackHeight = area.getHeight() * channelRackWeight / (channelRackWeight + mixerWeight);
    channelRack_.setBounds(area.removeFromTop(channelRackHeight));
    mixerView_.setBounds(area);
}
void MainComponent::setUnsavedPrompt(UnsavedPrompt prompt)
{
    unsavedPrompt_ = std::move(prompt);
}

void MainComponent::setTitleHandler(TitleHandler handler)
{
    titleHandler_ = std::move(handler);
    modifiedChanged(document_.isModified());
}

void MainComponent::requestClose(const std::function<void()>& close)
{
    confirmUnsaved(close);
}

void MainComponent::confirmUnsaved(const std::function<void()>& proceed)
{
    if (!unsavedPrompt_)
    {
        proceed();
        return;
    }
    // Safe if the prompt or the Save As dialog answers after this component is gone.
    const UnsavedSave save =
        [safeThis = juce::Component::SafePointer<MainComponent>(this)](const std::function<void(bool)>& done)
    {
        if (safeThis != nullptr)
        {
            safeThis->saveThen(done); // once the component is gone nothing is saved and nothing goes on
        }
    };
    confirmDiscardOrSave(document_, unsavedPrompt_, save, proceed);
}

void MainComponent::projectChanged(const Project& /*project*/)
{
}

void MainComponent::modifiedChanged(bool modified)
{
    if (titleHandler_)
    {
        const juce::String title = windowTitle(modified);
        titleHandler_(title);
    }
}
} // namespace beatrix
