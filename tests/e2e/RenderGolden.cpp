// Renders a .btx project to the WAV the golden render test compares against. Run it through
// scripts/render-golden.sh; the tests never write golden files.
#include <juce_core/juce_core.h>

#include <cstddef>
#include <iostream>
#include <span>

#include "GoldenRender.h"

namespace
{
int run(std::span<char*> args)
{
    if (args.size() != 3)
    {
        std::cerr << "usage: beatrix_render_golden <project.btx> <output.wav>\n";
        return 2;
    }
    const juce::File projectFile = juce::File::getCurrentWorkingDirectory().getChildFile(args[1]);
    const juce::File output = juce::File::getCurrentWorkingDirectory().getChildFile(args[2]);

    const auto loaded = beatrix::e2e::loadProjectFile(projectFile);
    if (!loaded.project.has_value())
    {
        std::cerr << loaded.error << '\n';
        return 1;
    }
    const auto rendered = beatrix::e2e::renderProject(*loaded.project);
    if (rendered.error.isNotEmpty())
    {
        std::cerr << rendered.error << '\n';
        return 1;
    }
    if (!output.getParentDirectory().createDirectory() ||
        !output.replaceWithData(rendered.wav.getData(), rendered.wav.getSize()))
    {
        std::cerr << "Cannot write " << output.getFullPathName() << '\n';
        return 1;
    }
    std::cout << "Wrote " << output.getFullPathName() << " (" << rendered.wav.getSize() << " bytes)\n";
    return 0;
}
} // namespace

int main(int argc, char** argv)
{
    try
    {
        return run(std::span<char*>(argv, static_cast<std::size_t>(argc)));
    }
    catch (...)
    {
        return 1;
    }
}
