#pragma once

#include <beatrix/model/Project.h>

#include <juce_core/juce_core.h>

namespace beatrix
{
inline constexpr int projectFormatVersion = 1;

// The .btx JSON of the project (ADR-0045). Sample paths are written relative to projectFile's directory.
juce::String saveProjectJson(const Project& project, const juce::File& projectFile);
} // namespace beatrix
