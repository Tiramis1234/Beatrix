#include <beatrix/gui/AppCommands.h>

#include <array>

namespace beatrix
{
namespace
{
struct FileCommand
{
    CommandId id;
    const char* name;
    const char* description;
    juce::juce_wchar key; // 0: no shortcut
    int modifiers;
};

// commandModifier is Ctrl on Windows and Linux, Cmd on macOS.
constexpr int command = juce::ModifierKeys::commandModifier;
constexpr int commandShift = juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier;

// The File menu's commands in menu order.
constexpr std::array<FileCommand, 7> fileCommandTable{{
    {CommandId::newProject, "New", "Starts a new project from the default kit", 'n', command},
    {CommandId::openProject, "Open...", "Opens a .btx project", 'o', command},
    {CommandId::saveProject, "Save", "Saves the project to its file", 's', command},
    {CommandId::saveProjectAs, "Save As...", "Saves the project to a new file", 's', commandShift},
    {CommandId::exportWav, "Export WAV...", "Renders the pattern to a WAV file", 'e', command},
    {CommandId::audioSettings, "Audio settings...", "Chooses the output device, sample rate and buffer size", 0, 0},
    {CommandId::quit, "Quit", "Closes Beatrix, asking about unsaved changes", 0, 0},
}};
} // namespace

juce::Array<juce::CommandID> fileCommands()
{
    juce::Array<juce::CommandID> commands;
    for (const auto& fileCommand : fileCommandTable)
    {
        commands.add(fileCommand.id);
    }
    return commands;
}

void describeFileCommand(juce::CommandID id, juce::ApplicationCommandInfo& info)
{
    for (const auto& fileCommand : fileCommandTable)
    {
        if (fileCommand.id != id)
        {
            continue;
        }
        // Named, so that no call takes a temporary Mull cannot remove (see ExportWavPanel.cpp).
        const juce::String name{fileCommand.name};
        const juce::String description{fileCommand.description};
        const juce::String category{"File"};
        info.setInfo(name, description, category, 0);
        if (fileCommand.key != 0)
        {
            const juce::KeyPress key(static_cast<int>(fileCommand.key), fileCommand.modifiers, 0);
            info.defaultKeypresses.add(key);
        }
    }
}
} // namespace beatrix
