#include <beatrix/model/DefaultProject.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

#include <array>

namespace
{
// The shipped kit in assets/samples; the build passes its path in BEATRIX_KIT_DIR.
juce::File kitDirectory()
{
    return {juce::String(BEATRIX_KIT_DIR)};
}

struct KitChannel
{
    int index;
    const char* file;
};

constexpr std::array<KitChannel, 6> kitChannels{{{.index = 0, .file = "kick.wav"},
                                                 {.index = 1, .file = "snare.wav"},
                                                 {.index = 2, .file = "closed-hat.wav"},
                                                 {.index = 3, .file = "open-hat.wav"},
                                                 {.index = 4, .file = "clap.wav"},
                                                 {.index = 7, .file = "perc.wav"}}};
} // namespace

TEST_CASE("default_project_names_channels_as_in_the_mockup")
{
    const auto project = beatrix::createDefaultProject(kitDirectory());
    const std::array<juce::String, 8> names{"Kick", "Snare", "Closed hat", "Open hat", "Clap", "Bass", "Lead", "Perc"};

    REQUIRE(project.channelCount() == 8);
    for (int channel = 0; channel < 8; ++channel)
    {
        CHECK(project.channel(channel).name() == names.at(static_cast<std::size_t>(channel)));
    }
}

TEST_CASE("default_sampler_channels_reference_kit_files")
{
    const auto project = beatrix::createDefaultProject(kitDirectory());

    for (const auto& kit : kitChannels)
    {
        const auto& channel = project.channel(kit.index);
        CHECK(channel.instrument() == beatrix::InstrumentType::sampler);
        const juce::File sample(channel.sampler().samplePath);
        CHECK(sample == kitDirectory().getChildFile(kit.file));
        CHECK(sample.existsAsFile());
    }
}

TEST_CASE("bass_and_lead_are_synth_channels")
{
    const auto project = beatrix::createDefaultProject(kitDirectory());

    CHECK(project.channel(5).instrument() == beatrix::InstrumentType::synth);
    CHECK(project.channel(6).instrument() == beatrix::InstrumentType::synth);
    CHECK(project.channel(5).sampler().samplePath.isEmpty());
    CHECK(project.channel(6).sampler().samplePath.isEmpty());
}
