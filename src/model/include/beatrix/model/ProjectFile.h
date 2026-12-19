#pragma once

#include <beatrix/model/Project.h>

#include <juce_core/juce_core.h>

#include <functional>
#include <optional>

namespace beatrix
{
// Version 2 (#172) adds "stepCount" and saves every one of the 64 steps of each pattern; version 1 files, which have 16
// steps per pattern and no step count, still load (ADR-0058).
inline constexpr int projectFormatVersion = 2;

// The .btx JSON of the project (ADR-0045). Sample paths are written relative to projectFile's directory.
juce::String saveProjectJson(const Project& project, const juce::File& projectFile);

struct ProjectLoadResult
{
    std::optional<Project> project; // empty on error
    juce::String error;             // set when project is empty
    juce::StringArray warnings;     // for example missing samples
};

// Reads the text of a .btx file (ADR-0047). Sample paths are resolved against projectFile's directory.
// fileExists is injected so unit tests do not touch the filesystem.
ProjectLoadResult loadProjectJson(const juce::String& json, const juce::File& projectFile,
                                  const std::function<bool(const juce::File&)>& fileExists);
} // namespace beatrix
