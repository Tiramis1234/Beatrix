#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Pattern.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectFile.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>

namespace
{
juce::File projectDirectory()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("beatrix-projects");
}

juce::File projectFileIn(const juce::File& directory)
{
    return directory.getChildFile("song.btx");
}

juce::var savedJson(const beatrix::Project& project, const juce::File& file = projectFileIn(projectDirectory()))
{
    const auto json = beatrix::saveProjectJson(project, file);
    juce::var parsed;
    const auto result = juce::JSON::parse(json, parsed);
    INFO(result.getErrorMessage());
    REQUIRE(result.wasOk());
    return parsed;
}

// The readers below fail the test, instead of crashing or reading void, when a key or an element is missing.
juce::var field(const juce::var& object, const char* name)
{
    const auto* dynamicObject = object.getDynamicObject();
    INFO("key " << name);
    REQUIRE(dynamicObject != nullptr);
    REQUIRE(dynamicObject->hasProperty(name));
    return dynamicObject->getProperty(name);
}

juce::var item(const juce::var& array, int index)
{
    const auto* elements = array.getArray();
    INFO("index " << index);
    REQUIRE(elements != nullptr);
    REQUIRE(index < elements->size());
    return elements->getUnchecked(index);
}

int sizeOf(const juce::var& array)
{
    const auto* elements = array.getArray();
    REQUIRE(elements != nullptr);
    return elements->size();
}

juce::var channelJson(const juce::var& json, int index)
{
    return item(field(json, "channels"), index);
}

juce::String samplePathOf(const juce::var& json, int channel)
{
    const auto path = field(field(channelJson(json, channel), "sampler"), "samplePath");
    REQUIRE(path.isString());
    return path.toString();
}

beatrix::SamplerParams samplerWithPath(const juce::String& path)
{
    return {.samplePath = path, .gainDb = 0.0F};
}

// Every value differs from its default, so a field written from the wrong source is caught.
beatrix::SynthParams distinctSynth(beatrix::Waveform waveform)
{
    return {.waveform = waveform,
            .attackMs = 12.0F,
            .decayMs = 340.0F,
            .sustain = 0.25F,
            .releaseMs = 780.0F,
            .cutoffHz = 1200.0F,
            .resonance = 0.5F,
            .gainDb = -3.0F,
            .note = 60};
}

// Split in two only to keep each Catch2-heavy helper under clang-tidy's complexity limit.
void checkDistinctEnvelope(const juce::var& synth)
{
    CHECK(static_cast<double>(field(synth, "attackMs")) == 12.0);
    CHECK(static_cast<double>(field(synth, "decayMs")) == 340.0);
    CHECK(static_cast<double>(field(synth, "sustain")) == 0.25);
    CHECK(static_cast<double>(field(synth, "releaseMs")) == 780.0);
}

void checkDistinctSynth(const juce::var& synth, const juce::String& waveform)
{
    CHECK(field(synth, "waveform").toString() == waveform);
    checkDistinctEnvelope(synth);
    CHECK(static_cast<double>(field(synth, "cutoffHz")) == 1200.0);
    CHECK(static_cast<double>(field(synth, "resonance")) == 0.5);
    CHECK(static_cast<double>(field(synth, "gainDb")) == -3.0);
    CHECK(field(synth, "note").isInt());
    CHECK(static_cast<int>(field(synth, "note")) == 60);
}

void checkMixer(const juce::var& mixer, const beatrix::MixerTrack& expected)
{
    CHECK(static_cast<double>(field(mixer, "volumeDb")) == static_cast<double>(expected.volumeDb));
    CHECK(static_cast<double>(field(mixer, "pan")) == static_cast<double>(expected.pan));
    CHECK(field(mixer, "mute").isBool());
    CHECK(static_cast<bool>(field(mixer, "mute")) == expected.mute);
    CHECK(field(mixer, "solo").isBool());
    CHECK(static_cast<bool>(field(mixer, "solo")) == expected.solo);
}

void checkSteps(const juce::var& channel, std::initializer_list<int> stepsOn)
{
    const auto steps = field(channel, "steps");
    REQUIRE(sizeOf(steps) == beatrix::maxStepsPerPattern); // every step is saved, those beyond the length too
    for (int step = 0; step < beatrix::maxStepsPerPattern; ++step)
    {
        INFO("step " << step);
        const auto value = item(steps, step);
        CHECK(value.isBool());
        CHECK(static_cast<bool>(value) == (std::ranges::find(stepsOn, step) != stepsOn.end()));
    }
}

juce::StringArray keysOf(const juce::var& object)
{
    const auto* dynamicObject = object.getDynamicObject();
    REQUIRE(dynamicObject != nullptr);
    juce::StringArray keys;
    for (const auto& property : dynamicObject->getProperties())
    {
        keys.add(property.name.toString());
    }
    keys.sort(false);
    return keys;
}

juce::StringArray sortedKeys(std::initializer_list<const char*> names)
{
    juce::StringArray keys(names);
    keys.sort(false);
    return keys;
}
} // namespace

TEST_CASE("saved_json_has_format_version_2")
{
    const auto json = savedJson(beatrix::Project{});

    CHECK(beatrix::projectFormatVersion == 2);
    CHECK(field(json, "formatVersion").isInt());
    CHECK(static_cast<int>(field(json, "formatVersion")) == 2);
}

TEST_CASE("save_writes_step_count")
{
    beatrix::Project project;
    CHECK(static_cast<int>(field(savedJson(project), "stepCount")) == 16);

    for (const int steps : beatrix::Project::allowedStepCounts)
    {
        INFO("steps " << steps);
        project.setStepCount(steps);
        const auto json = savedJson(project);
        CHECK(field(json, "stepCount").isInt());
        CHECK(static_cast<int>(field(json, "stepCount")) == steps);
    }
}

TEST_CASE("save_keeps_the_steps_beyond_the_step_count")
{
    beatrix::Project project;
    project.setStepCount(64);
    project.channel(0).pattern().setStep(2, true);
    project.channel(0).pattern().setStep(40, true);
    project.channel(0).pattern().setStep(63, true);
    project.setStepCount(16);

    checkSteps(channelJson(savedJson(project), 0), {2, 40, 63});
}

TEST_CASE("saved_json_contains_tempo_and_patterns")
{
    beatrix::Project project;
    project.setTempo(137.5);
    project.channel(0).setName("Kick");
    project.channel(0).pattern().setStep(0, true);
    project.channel(0).pattern().setStep(15, true);
    project.channel(1).pattern().setStep(4, true);

    const auto json = savedJson(project);

    CHECK(static_cast<double>(field(json, "tempo")) == 137.5);
    CHECK(field(channelJson(json, 0), "name").toString() == "Kick");
    checkSteps(channelJson(json, 0), {0, 15});
    checkSteps(channelJson(json, 1), {4});
}

TEST_CASE("saved_json_keeps_channel_order_and_count")
{
    beatrix::Project project;
    for (int removed = 0; removed < 5; ++removed)
    {
        REQUIRE(project.removeChannel(0));
    }
    REQUIRE(project.channelCount() == 3);

    const auto json = savedJson(project);

    REQUIRE(sizeOf(field(json, "channels")) == 3);
    CHECK(field(channelJson(json, 0), "name").toString() == "Channel 6");
    CHECK(field(channelJson(json, 1), "name").toString() == "Channel 7");
    CHECK(field(channelJson(json, 2), "name").toString() == "Channel 8");
}

TEST_CASE("saved_json_contains_instrument_parameters")
{
    const std::array waveforms{beatrix::Waveform::sine, beatrix::Waveform::saw, beatrix::Waveform::square,
                               beatrix::Waveform::triangle};
    const std::array<juce::String, 4> waveformNames{"sine", "saw", "square", "triangle"};
    beatrix::Project project;
    for (std::size_t index = 0; index < waveforms.size(); ++index)
    {
        auto& channel = project.channel(static_cast<int>(index));
        channel.setInstrument(beatrix::InstrumentType::synth);
        channel.setSynth(distinctSynth(waveforms.at(index)));
    }
    project.channel(4).setSampler({.samplePath = "", .gainDb = -9.0F, .pitchSemitones = -7.5F});

    const auto json = savedJson(project);

    for (std::size_t index = 0; index < waveforms.size(); ++index)
    {
        INFO("channel " << index);
        const auto channel = channelJson(json, static_cast<int>(index));
        CHECK(field(channel, "instrument").toString() == "synth");
        checkDistinctSynth(field(channel, "synth"), waveformNames.at(index));
    }

    const auto sampler = channelJson(json, 4);
    CHECK(field(sampler, "instrument").toString() == "sampler");
    CHECK(static_cast<double>(field(field(sampler, "sampler"), "gainDb")) == -9.0);
    CHECK(static_cast<double>(field(field(sampler, "sampler"), "pitch")) == -7.5);
    // The inactive instrument's parameters are kept too, so switching back restores them.
    CHECK(field(field(sampler, "synth"), "waveform").toString() == "saw");
    CHECK(static_cast<double>(field(field(channelJson(json, 0), "sampler"), "gainDb")) == 0.0);
    CHECK(static_cast<double>(field(field(channelJson(json, 0), "sampler"), "pitch")) == 0.0);
}

TEST_CASE("saved_json_contains_mixer_and_master")
{
    beatrix::Project project;
    const beatrix::MixerTrack channelTrack{.volumeDb = -12.0F, .pan = -0.5F, .mute = true, .solo = false};
    const beatrix::MixerTrack otherTrack{.volumeDb = 3.0F, .pan = 0.75F, .mute = false, .solo = true};
    const beatrix::MixerTrack masterTrack{.volumeDb = -6.0F, .pan = 0.25F, .mute = true, .solo = true};
    project.channel(0).setMixer(channelTrack);
    project.channel(1).setMixer(otherTrack);
    project.setMaster(masterTrack);

    const auto json = savedJson(project);

    checkMixer(field(channelJson(json, 0), "mixer"), channelTrack);
    checkMixer(field(channelJson(json, 1), "mixer"), otherTrack);
    checkMixer(field(json, "master"), masterTrack);
}

TEST_CASE("sample_paths_are_relative_to_the_project_file")
{
    const auto directory = projectDirectory();
    beatrix::Project project;
    project.channel(0).setSampler(samplerWithPath(directory.getChildFile("kick.wav").getFullPathName()));
    project.channel(1).setSampler(
        samplerWithPath(directory.getSiblingFile("kit").getChildFile("snare.wav").getFullPathName()));

    const auto json = savedJson(project, projectFileIn(directory));

    CHECK(samplePathOf(json, 0) == "kick.wav");
    CHECK(samplePathOf(json, 1) == "../kit/snare.wav");
}

TEST_CASE("relative_sample_paths_use_forward_slashes")
{
    // JUCE gives native separators, so on Windows this catches a path written with backslashes.
    const auto directory = projectDirectory();
    const auto sample = directory.getChildFile("samples").getChildFile("drums").getChildFile("hat.wav");
    beatrix::Project project;
    project.channel(0).setSampler(samplerWithPath(sample.getFullPathName()));

    const auto json = savedJson(project, projectFileIn(directory));

    CHECK(samplePathOf(json, 0) == "samples/drums/hat.wav");
}

TEST_CASE("empty_sample_path_is_saved_empty")
{
    beatrix::Project project;
    project.channel(0).setSampler(samplerWithPath(""));

    const auto json = savedJson(project);

    CHECK(samplePathOf(json, 0).isEmpty());
}

TEST_CASE("relative_sample_path_is_saved_unchanged")
{
    beatrix::Project project;
    project.channel(0).setSampler(samplerWithPath("kit/kick.wav"));

    const auto json = savedJson(project);

    CHECK(samplePathOf(json, 0) == "kit/kick.wav");
}

TEST_CASE("saved_json_has_no_gui_state")
{
    // Exact key sets: no window positions, sizes, open editors or selection may slip in.
    const auto json = savedJson(beatrix::Project{});

    CHECK(keysOf(json) == sortedKeys({"formatVersion", "stepCount", "tempo", "master", "channels"}));
    const auto channel = channelJson(json, 0);
    CHECK(keysOf(channel) == sortedKeys({"name", "instrument", "steps", "sampler", "synth", "mixer"}));
    CHECK(keysOf(field(channel, "sampler")) == sortedKeys({"samplePath", "gainDb", "pitch"}));
    CHECK(keysOf(field(channel, "synth")) == sortedKeys({"waveform", "attackMs", "decayMs", "sustain", "releaseMs",
                                                         "cutoffHz", "resonance", "gainDb", "note"}));
    CHECK(keysOf(field(channel, "mixer")) == sortedKeys({"volumeDb", "pan", "mute", "solo"}));
    CHECK(keysOf(field(json, "master")) == sortedKeys({"volumeDb", "pan", "mute", "solo"}));
}
