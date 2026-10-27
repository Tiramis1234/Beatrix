#include <beatrix/engine/WindowTitle.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/ProductInfo.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class MainWindow final : public juce::DocumentWindow
{
public:
    explicit MainWindow(const juce::String& title)
        : DocumentWindow(title, juce::Desktop::getInstance().getDefaultLookAndFeel().findColour(backgroundColourId),
                         allButtons)
    {
        auto content = std::make_unique<MainComponent>();
        content->setSize(defaultWidth, defaultHeight);

        setUsingNativeTitleBar(true);
        setContentOwned(content.release(), true);
        setResizable(true, true);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

private:
    static constexpr int defaultWidth = 1280;
    static constexpr int defaultHeight = 800;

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
        mainWindow = std::make_unique<MainWindow>(windowTitle());
    }

    void shutdown() override
    {
        mainWindow = nullptr;
    }

private:
    std::unique_ptr<MainWindow> mainWindow;
};
} // namespace beatrix

START_JUCE_APPLICATION(beatrix::Application)
