#include <beatrix/engine/WindowTitle.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/ProductInfo.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
// Stands in until #60 plays the engine (EngineTransport): remembers play/stop, makes no sound.
class IdleTransport final : public Transport
{
public:
    void play() override
    {
        playing = true;
    }

    void stop() override
    {
        playing = false;
    }

    [[nodiscard]] bool isPlaying() const override
    {
        return playing;
    }

    [[nodiscard]] int playheadStep() const override
    {
        return playing ? 0 : -1;
    }

private:
    bool playing = false;
};

class MainWindow final : public juce::DocumentWindow
{
public:
    MainWindow(const juce::String& title, ProjectDocument& document, Transport& transport)
        : DocumentWindow(title, colours::graphite, allButtons)
    {
        auto content = std::make_unique<MainComponent>(document, transport);
        content->setSize(MainComponent::minimumWidth, MainComponent::minimumHeight);
        auto* mainComponent = content.get();

        setUsingNativeTitleBar(true);
        setContentOwned(content.release(), true);
        setConstrainer(&mainComponent->boundsConstrainer());
        setResizable(true, true);
        centreWithSize(getWidth(), getHeight());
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
        mainWindow = std::make_unique<MainWindow>(windowTitle(), document, transport);
    }

    void shutdown() override
    {
        mainWindow = nullptr;
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
        lookAndFeel = nullptr;
    }

private:
    ProjectDocument document;
    IdleTransport transport;
    std::unique_ptr<BeatrixLookAndFeel> lookAndFeel;
    std::unique_ptr<MainWindow> mainWindow;
};
} // namespace beatrix

START_JUCE_APPLICATION(beatrix::Application)
