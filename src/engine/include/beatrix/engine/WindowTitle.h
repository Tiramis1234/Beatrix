#pragma once

#include <juce_core/juce_core.h>

namespace beatrix
{
juce::String windowTitle();
// The title with " *" at the end while the project has unsaved changes.
juce::String windowTitle(bool modified);
} // namespace beatrix
