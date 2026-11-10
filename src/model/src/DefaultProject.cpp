#include <beatrix/model/DefaultProject.h>
#include <beatrix/model/InstrumentParams.h>

#include <juce_core/juce_core.h>

#include <array>

namespace beatrix
{
namespace
{
struct ChannelSetup
{
    const char* name;
    const char* sampleFile; // nullptr for a synth channel
};

constexpr std::array<ChannelSetup, Project::maxChannels> mockupChannels{
    {{.name = "Kick", .sampleFile = "kick.wav"},
     {.name = "Snare", .sampleFile = "snare.wav"},
     {.name = "Closed hat", .sampleFile = "closed-hat.wav"},
     {.name = "Open hat", .sampleFile = "open-hat.wav"},
     {.name = "Clap", .sampleFile = "clap.wav"},
     {.name = "Bass", .sampleFile = nullptr},
     {.name = "Lead", .sampleFile = nullptr},
     {.name = "Perc", .sampleFile = "perc.wav"}}};
} // namespace

Project createDefaultProject(const juce::File& kitDirectory)
{
    Project project;
    for (int index = 0; index < Project::maxChannels; ++index)
    {
        const auto& setup = mockupChannels.at(static_cast<std::size_t>(index));
        auto& channel = project.channel(index);
        channel.setName(setup.name);
        if (setup.sampleFile == nullptr)
        {
            channel.setInstrument(InstrumentType::synth);
            continue;
        }
        auto sampler = channel.sampler();
        sampler.samplePath = kitDirectory.getChildFile(setup.sampleFile).getFullPathName();
        channel.setSampler(sampler);
    }
    return project;
} // GCOVR_EXCL_LINE: GCC puts the cleanup of project, which only an exception reaches, on this line
} // namespace beatrix
