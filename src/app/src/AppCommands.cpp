#include <beatrix/gui/AppCommands.h>

namespace beatrix
{
namespace
{
const juce::String fileCategory{"File"};
// commandModifier is Ctrl on Windows and Linux, Cmd on macOS.
constexpr int command = juce::ModifierKeys::commandModifier;
constexpr int commandShift = juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier;
} // namespace

juce::Array<juce::CommandID> fileCommands()
{
    return {CommandId::newProject, CommandId::openProject,   CommandId::saveProject, CommandId::saveProjectAs,
            CommandId::exportWav,  CommandId::audioSettings, CommandId::quit};
}

void describeFileCommand(juce::CommandID id, juce::ApplicationCommandInfo& info)
{
    switch (id)
    {
    case CommandId::newProject:
        info.setInfo("New", "Starts a new project from the default kit", fileCategory, 0);
        info.addDefaultKeypress('n', command);
        break;
    case CommandId::openProject:
        info.setInfo("Open...", "Opens a .btx project", fileCategory, 0);
        info.addDefaultKeypress('o', command);
        break;
    case CommandId::saveProject:
        info.setInfo("Save", "Saves the project to its file", fileCategory, 0);
        info.addDefaultKeypress('s', command);
        break;
    case CommandId::saveProjectAs:
        info.setInfo("Save As...", "Saves the project to a new file", fileCategory, 0);
        info.addDefaultKeypress('s', commandShift);
        break;
    case CommandId::exportWav:
        info.setInfo("Export WAV...", "Renders the pattern to a WAV file", fileCategory, 0);
        info.addDefaultKeypress('e', command);
        break;
    case CommandId::audioSettings:
        info.setInfo("Audio settings...", "Chooses the output device, sample rate and buffer size", fileCategory, 0);
        break;
    case CommandId::quit:
        info.setInfo("Quit", "Closes Beatrix, asking about unsaved changes", fileCategory, 0);
        break;
    default:
        break;
    }
}
} // namespace beatrix
