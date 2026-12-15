#include <beatrix/engine/WindowTitle.h>
#include <beatrix/gui/AudioSettings.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ExportWavPanel.h>
#include <beatrix/gui/Logo.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/UnsavedChanges.h>
#include <beatrix/gui/WindowState.h>
#include <beatrix/model/DefaultProject.h>
#include <beatrix/model/ProductInfo.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <optional>

namespace beatrix
{
namespace
{
// The user settings file, e.g. ~/.config/Beatrix/Beatrix.settings on Linux and %APPDATA%\Beatrix on Windows.
juce::PropertiesFile::Options userSettingsOptions()
{
    juce::PropertiesFile::Options options;
    options.applicationName = productName();
#if JUCE_LINUX
    options.folderName = ".config/" + productName(); // JUCE puts the folder in ~ on Linux
#else
    options.folderName = productName();
#endif
    options.filenameSuffix = "settings";
    options.osxLibrarySubFolder = "Application Support";
    return options;
}

// Asks for the WAV file to write with the system's save dialog; a name without .wav gets it.
void chooseWavFile(const std::function<void(const juce::File&)>& chosen)
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Export WAV", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Beatrix.wav"),
        "*.wav");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles |
                             juce::FileBrowserComponent::warnAboutOverwriting,
                         [chooser, chosen](const juce::FileChooser& closed)
                         {
                             const auto file = closed.getResult();
                             chosen(file == juce::File() ? file : file.withFileExtension("wav"));
                         });
}

// Asks for the .btx file to save to, suggesting the current file, or Documents/untitled.btx for a new project.
void chooseProjectFile(const juce::File& current, const std::function<void(const juce::File&)>& chosen)
{
    const auto suggestion =
        current == juce::File()
            ? juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("untitled.btx")
            : current;
    auto chooser = std::make_shared<juce::FileChooser>("Save project", suggestion, "*.btx");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles |
                             juce::FileBrowserComponent::warnAboutOverwriting,
                         [chooser, chosen](const juce::FileChooser& closed) { chosen(closed.getResult()); });
}

// Asks for the .btx file to open, starting at the current file or in Documents.
void chooseProjectToOpen(const juce::File& current, const std::function<void(const juce::File&)>& chosen)
{
    const auto start =
        current == juce::File() ? juce::File::getSpecialLocation(juce::File::userDocumentsDirectory) : current;
    auto chooser = std::make_shared<juce::FileChooser>("Open project", start, "*.btx");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [chooser, chosen](const juce::FileChooser& closed) { chosen(closed.getResult()); });
}

std::optional<juce::String> readProjectFile(const juce::File& file)
{
    juce::FileInputStream stream(file);
    if (!stream.openedOk())
    {
        return std::nullopt;
    }
    return stream.readEntireStreamAsString();
}

void showOpenError(const juce::File& file, const juce::String& error)
{
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Open project",
                                           "Cannot open " + file.getFullPathName() + "\n\n" + error);
}

void showOpenWarnings(const juce::StringArray& warnings)
{
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Open project",
                                           warnings.joinIntoString("\n"));
}

// Writes through a temporary file, so a failed save leaves the previous file as it was.
bool writeProjectFile(const juce::File& file, const juce::String& json)
{
    const juce::TemporaryFile temporary(file);
    return temporary.getFile().replaceWithText(json, false, false, "\n") &&
           temporary.overwriteTargetFileWithTemporary();
}

void showSaveError(const juce::File& file)
{
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Save project",
                                           "Cannot save " + file.getFullPathName());
}

// Asks what to do with unsaved changes. The alert window returns 1 for its first button, 2 for the second and 0 for
// the last one or Escape.
void askAboutUnsavedChanges(const std::function<void(UnsavedChoice)>& answer)
{
    const auto options = juce::MessageBoxOptions()
                             .withIconType(juce::MessageBoxIconType::QuestionIcon)
                             .withTitle("Unsaved changes")
                             .withMessage("Save the changes to this project before it is closed?")
                             .withButton("Save")
                             .withButton("Discard")
                             .withButton("Cancel");
    juce::AlertWindow::showAsync(options,
                                 [answer](int result)
                                 {
                                     if (result == 1)
                                     {
                                         answer(UnsavedChoice::save);
                                     }
                                     else if (result == 2)
                                     {
                                         answer(UnsavedChoice::discard);
                                     }
                                     else
                                     {
                                         answer(UnsavedChoice::cancel);
                                     }
                                 });
}

// Opens the Export WAV dialog. MainWindow deletes it with the window, which cancels a running export.
void showExportDialog(ProjectDocument& document, const SampleLoader& loader)
{
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(new ExportWavPanel(document, loader, chooseWavFile));
    options.dialogTitle = "Export WAV";
    options.dialogBackgroundColour =
        juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    options.useNativeTitleBar = false;
    options.resizable = false;
    options.launchAsync();
}
} // namespace

class MainWindow final : public juce::DocumentWindow
{
public:
    explicit MainWindow(const juce::String& title) : DocumentWindow(title, colours::graphite, allButtons)
    {
        auto content = std::make_unique<MainComponent>();
        content->setSize(MainComponent::minimumWidth, MainComponent::minimumHeight);
        auto* mainComponent = content.get();

        setUsingNativeTitleBar(true);
        // The logo mark in the title bar and the taskbar; the build gives the executable the same icon.
        setIcon(logoImage());
        setContentOwned(content.release(), true);
        // File, Edit, View and Help above the content (on macOS too, so the window looks the same everywhere).
        setMenuBar(mainComponent);
        setConstrainer(&mainComponent->boundsConstrainer());
        setResizable(true, true);
        // Where the user left the window, or centred at the minimum size on the first start.
        if (!restoreWindowState(*this, loadWindowState(userSettings_), MainComponent::minimumWidth,
                                MainComponent::minimumHeight))
        {
            centreWithSize(getWidth(), getHeight());
        }
        // The stored output, or the default one (WASAPI shared on Windows) on the first start.
        auto& deviceManager = mainComponent->audioHost().deviceManager();
        audioSettings_.restore(deviceManager);
        mainComponent->setAudioSettingsHandler([this, &deviceManager]
                                               { showAudioSettingsDialog(deviceManager, audioSettings_); });
        mainComponent->setExportHandler([this, mainComponent]
                                        { showExportDialog(mainComponent->document(), exportLoader_); });
        mainComponent->setQuitHandler([] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); });
        // After the device has started, so the kit is loaded at its sample rate. The build copies the kit next to
        // the binary.
        const auto kitDirectory =
            juce::File::getSpecialLocation(juce::File::currentExecutableFile).getSiblingFile("samples");
        mainComponent->document().replace(createDefaultProject(kitDirectory));
        mainComponent->setNewProjectFactory([kitDirectory] { return createDefaultProject(kitDirectory); });
        mainComponent->setProjectFileChooser([mainComponent](const std::function<void(const juce::File&)>& chosen)
                                             { chooseProjectFile(mainComponent->projectFile(), chosen); });
        mainComponent->setProjectFileWriter(writeProjectFile);
        mainComponent->setSaveErrorHandler(showSaveError);
        mainComponent->setProjectOpenChooser([mainComponent](const std::function<void(const juce::File&)>& chosen)
                                             { chooseProjectToOpen(mainComponent->projectFile(), chosen); });
        mainComponent->setProjectFileReader(readProjectFile);
        mainComponent->setOpenErrorHandler(showOpenError);
        mainComponent->setOpenWarningHandler(showOpenWarnings);
        mainComponent->setUnsavedPrompt(askAboutUnsavedChanges);
        // The title ends with " *" while the project has unsaved changes.
        mainComponent->setTitleHandler([this](const juce::String& title) { setName(title); });
        mainComponent_ = mainComponent;
        // The shortcuts also work when the window itself has the focus, for example after the menu bar was used.
        addKeyListener(mainComponent->commandManager().getKeyMappings());
        setVisible(true);
        // The shortcuts reach the main component's key mappings through the focus.
        mainComponent->grabKeyboardFocus();
    }

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;
    MainWindow(MainWindow&&) = delete;
    MainWindow& operator=(MainWindow&&) = delete;

    ~MainWindow() override
    {
        saveWindowState(userSettings_, getWindowStateAsString());
        // The menu bar and the key listener belong to the content, which goes with this window.
        removeKeyListener(mainComponent_->commandManager().getKeyMappings());
        setMenuBar(nullptr);
        // An open audio settings or export dialog uses the device manager, the store, the document or the loader,
        // which go with this window.
        for (int index = juce::TopLevelWindow::getNumTopLevelWindows() - 1; index >= 0; --index)
        {
            delete dynamic_cast<juce::DialogWindow*>(juce::TopLevelWindow::getTopLevelWindow(index));
        }
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

    // Quits once unsaved changes are saved or discarded; Cancel keeps the window open.
    void requestQuit()
    {
        mainComponent_->requestClose([] { juce::JUCEApplication::quit(); });
    }

private:
    MainComponent* mainComponent_ = nullptr; // the window's content
    juce::PropertiesFile userSettings_{userSettingsOptions()};
    AudioSettingsStore audioSettings_{userSettings_};
    // Loads the samples of an export at its rate, on the export's thread.
    SampleLoader exportLoader_{[](const juce::String& path) { return juce::File(path).createInputStream(); }};

    JUCE_LEAK_DETECTOR(MainWindow)
};

class Application final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override
    {
        return productName();
    }

    const juce::String getApplicationVersion() override
    {
        return productVersion();
    }

    void initialise(const juce::String& /*commandLine*/) override
    {
        lookAndFeel = std::make_unique<BeatrixLookAndFeel>();
        juce::LookAndFeel::setDefaultLookAndFeel(lookAndFeel.get());
        mainWindow = std::make_unique<MainWindow>(windowTitle());
    }

    // The close button, Alt+F4 and the system's quit all come here.
    void systemRequestedQuit() override
    {
        if (mainWindow != nullptr)
        {
            mainWindow->requestQuit();
            return;
        }
        quit();
    }

    void shutdown() override
    {
        mainWindow = nullptr;
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
        lookAndFeel = nullptr;
    }

private:
    std::unique_ptr<BeatrixLookAndFeel> lookAndFeel;
    std::unique_ptr<MainWindow> mainWindow;
};
} // namespace beatrix

START_JUCE_APPLICATION(beatrix::Application)
