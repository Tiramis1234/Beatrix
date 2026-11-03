#include <beatrix/engine/WindowTitle.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/ProductInfo.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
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
        // Output only; the settings dialog in #36 will replace this default.
        mainComponent->audioHost().deviceManager().initialiseWithDefaultDevices(0, 2);
        setVisible(true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

private:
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
