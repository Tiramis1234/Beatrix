#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
// Every command of the app, registered in MainComponent's juce::ApplicationCommandManager (ADR-0058). The menu bar and
// the shortcuts both invoke them. The later items get their behaviour in their own issues (#167 to #170, #174).
enum CommandId : int // NOLINT(performance-enum-size): the contract of #166, and juce::CommandID is an int
{
    newProject = 1,
    openProject,
    saveProject,
    saveProjectAs,
    exportWav,
    audioSettings,
    quit,
    undo,
    redo,
    clearAllSteps,
    toggleTheme,
    showShortcuts,
    playStop,
    stepBack,
    stepForward
};

// The commands of the File menu, in menu order.
juce::Array<juce::CommandID> fileCommands();

// Fills in the name, description, category and default shortcut of a File command; other ids are left as they are.
void describeFileCommand(juce::CommandID id, juce::ApplicationCommandInfo& info);
} // namespace beatrix
