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
// commandModifier is Ctrl on Windows and Linux, Cmd on macOS.
const juce::KeyPress saveKey{'s', juce::ModifierKeys::commandModifier, 0};
const juce::KeyPress saveAsKey{'s', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0};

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
    // Keys the focused child does not use (Ctrl+S, Ctrl+Shift+S) come up to here.
    setWantsKeyboardFocus(true);

    addAndMakeVisible(transportBar_);
    addAndMakeVisible(channelRack_);
    addAndMakeVisible(mixerView_);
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

void MainComponent::saveProjectAs()
{
    if (!projectFileChooser_)
    {
        return;
    }
    // Safe if the dialog answers after this component is gone.
    projectFileChooser_(
        [safeThis = juce::Component::SafePointer<MainComponent>(this)](const juce::File& chosen)
        {
            if (safeThis != nullptr && chosen != juce::File())
            {
                safeThis->writeProjectTo(chosen.withFileExtension(projectFileExtension));
            }
        });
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
    return true;
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == saveKey)
    {
        saveProject();
        return true;
    }
    if (key == saveAsKey)
    {
        saveProjectAs();
        return true;
    }
    return false;
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    transportBar_.setBounds(area.removeFromTop(transportBarHeight));

    const auto channelRackHeight = area.getHeight() * channelRackWeight / (channelRackWeight + mixerWeight);
    channelRack_.setBounds(area.removeFromTop(channelRackHeight));
    mixerView_.setBounds(area);
}
} // namespace beatrix
