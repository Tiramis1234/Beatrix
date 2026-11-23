#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/InstrumentEditorWindows.h>

#include <cstddef>
#include <memory>

namespace beatrix
{
namespace
{
// Its content is the editor, which sets its own size; the window follows it.
class EditorWindow final : public juce::DocumentWindow
{
public:
    EditorWindow(const juce::String& title, std::unique_ptr<InstrumentEditor> editor)
        : juce::DocumentWindow(title, colours::graphite, closeButton)
    {
        setUsingNativeTitleBar(false); // a native one needs a window manager, which the headless tests lack
        setContentOwned(editor.release(), true);
        setResizable(false, false);
    }

    // Hidden, not destroyed, so the next open() shows the same window where the user left it.
    void closeButtonPressed() override
    {
        setVisible(false);
    }

private:
    JUCE_LEAK_DETECTOR(EditorWindow)
};

bool isValidIndex(int channelIndex)
{
    return channelIndex >= 0 && channelIndex < Project::maxChannels;
}
} // namespace

InstrumentEditorWindows::InstrumentEditorWindows(ProjectDocument& document, Transport& preview)
    : document_(document), preview_(preview)
{
    document_.addListener(this);
}

InstrumentEditorWindows::~InstrumentEditorWindows()
{
    document_.removeListener(this);
}

void InstrumentEditorWindows::open(int channelIndex)
{
    if (!isValidIndex(channelIndex) || channelIndex >= document_.project().channelCount())
    {
        return;
    }

    auto& window = windows_.at(static_cast<std::size_t>(channelIndex));
    if (window == nullptr)
    {
        window = std::make_unique<EditorWindow>(document_.project().channel(channelIndex).name(),
                                                std::make_unique<InstrumentEditor>(document_, channelIndex, preview_));
        window->centreWithSize(window->getWidth(), window->getHeight());
    }
    window->setVisible(true);
    window->toFront(true);
}

juce::DocumentWindow* InstrumentEditorWindows::window(int channelIndex) const
{
    return isValidIndex(channelIndex) ? windows_.at(static_cast<std::size_t>(channelIndex)).get() : nullptr;
}

void InstrumentEditorWindows::projectChanged(const Project& project)
{
    for (int channel = 0; channel < Project::maxChannels; ++channel)
    {
        auto& window = windows_.at(static_cast<std::size_t>(channel));
        if (window == nullptr)
        {
            continue;
        }
        if (channel >= project.channelCount())
        {
            window.reset(); // its editor stops listening as it goes, so it is not called with this change
            continue;
        }
        window->setName(project.channel(channel).name());
    }
}
} // namespace beatrix
