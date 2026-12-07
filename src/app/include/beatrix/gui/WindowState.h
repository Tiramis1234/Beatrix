#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
// The main window's position and size stay in the user settings, not in the project, so they stay with the machine.
// The state is the string from ResizableWindow::getWindowStateAsString().

// The stored state, or an empty string if none is stored.
juce::String loadWindowState(juce::PropertiesFile& settings);

// Stores the state and writes the settings file.
void saveWindowState(juce::PropertiesFile& settings, const juce::String& state);

// Moves and resizes the window to the state, enlarged to at least minWidth x minHeight. Returns false and leaves the
// window as it was if the state is empty or invalid, so the caller can use its default size.
bool restoreWindowState(juce::ResizableWindow& window, const juce::String& state, int minWidth, int minHeight);
} // namespace beatrix
