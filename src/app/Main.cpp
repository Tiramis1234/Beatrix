#include <beatrix/engine/WindowTitle.h>
#include <beatrix/gui/AudioSettings.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/DefaultProject.h>
#include <beatrix/model/ProductInfo.h>

#include <juce_gui_basics/juce_gui_basics.h>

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
        setContentOwned(content.release(), true);
        setConstrainer(&mainComponent->boundsConstrainer());
        setResizable(true, true);
        centreWithSize(getWidth(), getHeight());
        // The stored output, or the default one (WASAPI shared on Windows) on the first start.
        auto& deviceManager = mainComponent->audioHost().deviceManager();
        audioSettings_.restore(deviceManager);
        mainComponent->transportBar().setAudioSettingsHandler(
            [this, &deviceManager] { showAudioSettingsDialog(deviceManager, audioSettings_); });
        // After the device has started, so the kit is loaded at its sample rate. The build copies the kit next to
        // the binary.
        const auto kitDirectory =
            juce::File::getSpecialLocation(juce::File::currentExecutableFile).getSiblingFile("samples");
        mainComponent->document().replace(createDefaultProject(kitDirectory));
        setVisible(true);
    }

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;
    MainWindow(MainWindow&&) = delete;
    MainWindow& operator=(MainWindow&&) = delete;

    ~MainWindow() override
    {
        // An open audio settings dialog uses the device manager and the store, which go with this window.
        for (int index = juce::TopLevelWindow::getNumTopLevelWindows() - 1; index >= 0; --index)
        {
            delete dynamic_cast<juce::DialogWindow*>(juce::TopLevelWindow::getTopLevelWindow(index));
        }
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

private:
    juce::PropertiesFile userSettings_{userSettingsOptions()};
    AudioSettingsStore audioSettings_{userSettings_};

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
