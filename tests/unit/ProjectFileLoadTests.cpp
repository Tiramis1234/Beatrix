#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectFile.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

#include <array>
#include <cstddef>
#include <functional>

namespace
{
juce::File projectDirectory()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("beatrix-projects");
}

juce::File projectFile()
{
    return projectDirectory().getChildFile("song.btx");
}

beatrix::ProjectLoadResult load(const juce::String& json)
{
    return beatrix::loadProjectJson(json, projectFile(), [](const juce::File& /*sample*/) { return true; });
}

juce::String savedDefault()
{
    return beatrix::saveProjectJson(beatrix::Project{}, projectFile());
}

// The saved default project with one change made to its parsed JSON.
juce::String edited(const std::function<void(juce::DynamicObject&)>& edit)
{
    juce::var root = juce::JSON::parse(savedDefault());
    REQUIRE(root.getDynamicObject() != nullptr);
    edit(*root.getDynamicObject());
    return juce::JSON::toString(root);
}

juce::DynamicObject& firstChannel(juce::DynamicObject& root)
{
    auto* channels = root.getProperty("channels").getArray();
    REQUIRE(channels != nullptr);
    auto* channel = channels->getReference(0).getDynamicObject();
    REQUIRE(channel != nullptr);
    return *channel;
}

juce::DynamicObject& child(juce::DynamicObject& object, const char* name)
{
    auto* value = object.getProperty(name).getDynamicObject();
    REQUIRE(value != nullptr);
    return *value;
}

void checkRejected(const juce::String& json, const juce::String& expectedInError)
{
    const auto result = load(json);
    INFO("error: " << result.error);
    INFO("expected: " << expectedInError);
    CHECK_FALSE(result.project.has_value());
    CHECK(result.error.contains(expectedInError));
}

// Every value differs from its default, so a field read into the wrong place is caught.
beatrix::Project distinctProject()
{
    beatrix::Project project;
    while (project.channelCount() > 4)
    {
        REQUIRE(project.removeChannel(0));
    }
    project.setTempo(137.5);
    project.setStepCount(32);
    project.setMaster({.volumeDb = -6.0F, .pan = 0.3F, .mute = true, .solo = true});
    const std::array waveforms{beatrix::Waveform::sine, beatrix::Waveform::saw, beatrix::Waveform::square,
                               beatrix::Waveform::triangle};
    for (int index = 0; index < project.channelCount(); ++index)
    {
        auto& channel = project.channel(index);
        channel.setName(juce::String::fromUTF8("Za\xc5\xbc \"") + juce::String(index) + "\"");
        channel.setInstrument(index % 2 == 0 ? beatrix::InstrumentType::synth : beatrix::InstrumentType::sampler);
        channel.pattern().setStep(index, true);
        channel.pattern().setStep(15 - index, true);
        channel.pattern().setStep(40 + index, true); // beyond the 32 steps: kept by a round trip all the same
        const auto sample = projectDirectory().getChildFile("kit").getChildFile(juce::String(index) + ".wav");
        channel.setSampler({.samplePath = sample.getFullPathName(), .gainDb = -9.1F, .pitchSemitones = -11.5F});
        channel.setSynth({.waveform = waveforms.at(static_cast<std::size_t>(index)),
                          .attackMs = 12.3F,
                          .decayMs = 340.7F,
                          .sustain = 0.1F,
                          .releaseMs = 780.9F,
                          .cutoffHz = 1234.5F,
                          .resonance = 0.9F,
                          .gainDb = -3.3F,
                          .note = 61});
        channel.setMixer({.volumeDb = -12.7F, .pan = -0.7F, .mute = true, .solo = true});
    }
    return project;
}
} // namespace

TEST_CASE("save_then_load_round_trips")
{
    const auto project = distinctProject();

    const auto result = load(beatrix::saveProjectJson(project, projectFile()));

    INFO(result.error);
    REQUIRE(result.project.has_value());
    CHECK(result.project.value_or(beatrix::Project{}) == project);
    CHECK(result.error.isEmpty());
    CHECK(result.warnings.isEmpty());
}

TEST_CASE("pitch_round_trips_through_btx")
{
    beatrix::Project project;
    project.channel(0).setSampler({.samplePath = "", .gainDb = 0.0F, .pitchSemitones = 7.25F});
    project.channel(1).setSampler({.samplePath = "", .gainDb = 0.0F, .pitchSemitones = beatrix::minPitchSemitones});
    project.channel(2).setSampler({.samplePath = "", .gainDb = 0.0F, .pitchSemitones = beatrix::maxPitchSemitones});

    const auto result = load(beatrix::saveProjectJson(project, projectFile()));

    INFO(result.error);
    REQUIRE(result.project.has_value());
    const auto loaded = result.project.value_or(beatrix::Project{});
    CHECK(loaded.channel(0).sampler().pitchSemitones == 7.25F);
    CHECK(loaded.channel(1).sampler().pitchSemitones == beatrix::minPitchSemitones);
    CHECK(loaded.channel(2).sampler().pitchSemitones == beatrix::maxPitchSemitones);
}

TEST_CASE("missing_pitch_key_loads_as_zero")
{
    beatrix::Project project;
    project.channel(0).setSampler({.samplePath = "", .gainDb = -2.0F, .pitchSemitones = 5.0F});
    const auto saved = beatrix::saveProjectJson(project, projectFile());
    juce::var root = juce::JSON::parse(saved);
    REQUIRE(root.getDynamicObject() != nullptr);
    child(firstChannel(*root.getDynamicObject()), "sampler").removeProperty("pitch");

    const auto result = load(juce::JSON::toString(root));

    INFO(result.error);
    REQUIRE(result.project.has_value());
    const auto sampler = result.project.value_or(beatrix::Project{}).channel(0).sampler();
    CHECK(sampler.pitchSemitones == 0.0F);
    CHECK(sampler.gainDb == -2.0F);
}

TEST_CASE("mistyped_pitch_is_rejected")
{
    checkRejected(
        edited([](juce::DynamicObject& root) { child(firstChannel(root), "sampler").setProperty("pitch", "+3"); }),
        "channels[0].sampler.pitch");
}

TEST_CASE("newer_format_version_is_rejected")
{
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("formatVersion", 3); }),
                  "saved by a newer Beatrix (format version 3)");
}

TEST_CASE("unknown_format_version_is_rejected")
{
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("formatVersion", 0); }),
                  "unknown format version 0");
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("formatVersion", "1"); }), "formatVersion");
}

TEST_CASE("missing_format_version_is_rejected")
{
    checkRejected(edited([](juce::DynamicObject& root) { root.removeProperty("formatVersion"); }), "formatVersion");
}

TEST_CASE("malformed_json_is_rejected")
{
    checkRejected(savedDefault().dropLastCharacters(10), "not valid JSON");
    checkRejected(savedDefault() + "garbage", "not valid JSON");
    checkRejected("", "not valid JSON");
    checkRejected("[1, 2]", "not valid JSON");
    checkRejected("not json", "not valid JSON");
}

TEST_CASE("missing_or_mistyped_root_field_is_rejected")
{
    const auto noTempo = load(edited([](juce::DynamicObject& root) { root.removeProperty("tempo"); }));
    CHECK(noTempo.error == "The project file has a missing or invalid value: tempo");
    checkRejected(edited([](juce::DynamicObject& root) { root.removeProperty("tempo"); }), "tempo");
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("tempo", "fast"); }), "tempo");
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("master", 1); }), "master");
    checkRejected(edited([](juce::DynamicObject& root) { child(root, "master").removeProperty("pan"); }), "master.pan");
    checkRejected(edited([](juce::DynamicObject& root) { child(root, "master").setProperty("mute", 1); }),
                  "master.mute");
    checkRejected(edited([](juce::DynamicObject& root) { child(root, "master").setProperty("solo", "no"); }),
                  "master.solo");
    checkRejected(edited([](juce::DynamicObject& root) { child(root, "master").removeProperty("volumeDb"); }),
                  "master.volumeDb");
    checkRejected(edited([](juce::DynamicObject& root) { root.removeProperty("channels"); }), "channels");
}

TEST_CASE("missing_or_mistyped_channel_field_is_rejected")
{
    for (const auto* name : {"name", "instrument", "steps", "sampler", "synth", "mixer"})
    {
        checkRejected(edited([name](juce::DynamicObject& root) { firstChannel(root).removeProperty(name); }),
                      "channels[0]." + juce::String(name));
        checkRejected(edited([name](juce::DynamicObject& root) { firstChannel(root).setProperty(name, 7); }),
                      "channels[0]." + juce::String(name));
    }
    checkRejected(edited([](juce::DynamicObject& root) { firstChannel(root).setProperty("name", "  "); }),
                  "channels[0].name");
    checkRejected(edited([](juce::DynamicObject& root) { firstChannel(root).setProperty("instrument", "organ"); }),
                  "channels[0].instrument");
    checkRejected(
        edited([](juce::DynamicObject& root) { root.getProperty("channels").getArray()->set(0, juce::var(3)); }),
        "channels[0]");
}

TEST_CASE("missing_or_mistyped_instrument_field_is_rejected")
{
    for (const auto* name : {"samplePath", "gainDb"})
    {
        checkRejected(
            edited([name](juce::DynamicObject& root) { child(firstChannel(root), "sampler").removeProperty(name); }),
            "channels[0].sampler." + juce::String(name));
    }
    for (const auto* name :
         {"waveform", "attackMs", "decayMs", "sustain", "releaseMs", "cutoffHz", "resonance", "gainDb", "note"})
    {
        checkRejected(
            edited([name](juce::DynamicObject& root) { child(firstChannel(root), "synth").removeProperty(name); }),
            "channels[0].synth." + juce::String(name));
    }
    checkRejected(
        edited([](juce::DynamicObject& root) { child(firstChannel(root), "synth").setProperty("waveform", "noise"); }),
        "channels[0].synth.waveform");
    checkRejected(
        edited([](juce::DynamicObject& root) { child(firstChannel(root), "synth").setProperty("note", 48.5); }),
        "channels[0].synth.note");
    checkRejected(edited([](juce::DynamicObject& root) { child(firstChannel(root), "mixer").removeProperty("pan"); }),
                  "channels[0].mixer.pan");
}

TEST_CASE("step_count_round_trips_for_every_allowed_value")
{
    for (const int steps : beatrix::Project::allowedStepCounts)
    {
        INFO("steps " << steps);
        beatrix::Project project;
        project.setStepCount(steps);

        const auto result = load(beatrix::saveProjectJson(project, projectFile()));

        INFO(result.error);
        REQUIRE(result.project.has_value());
        CHECK(result.project.value_or(beatrix::Project{}).stepCount() == steps);
    }
}

TEST_CASE("steps_beyond_the_step_count_survive_a_round_trip")
{
    beatrix::Project project;
    project.setStepCount(64);
    project.channel(0).pattern().setStep(50, true);
    project.setStepCount(16);

    const auto result = load(beatrix::saveProjectJson(project, projectFile()));

    REQUIRE(result.project.has_value());
    auto loaded = result.project.value_or(beatrix::Project{});
    CHECK(loaded.stepCount() == 16);
    CHECK(loaded.channel(0).pattern().isStepOn(50));
}

TEST_CASE("invalid_step_count_is_rejected")
{
    checkRejected(edited([](juce::DynamicObject& root) { root.removeProperty("stepCount"); }), "stepCount");
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("stepCount", "32"); }), "stepCount");
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("stepCount", 32.5); }), "stepCount");
    for (const int steps : {0, -16, 8, 20, 48, 65, 128})
    {
        INFO("steps " << steps);
        checkRejected(edited([steps](juce::DynamicObject& root) { root.setProperty("stepCount", steps); }),
                      "stepCount");
    }
}

TEST_CASE("version_1_file_loads_with_16_steps")
{
    // What Beatrix 1 saved: no stepCount, and 16 steps per channel.
    const auto v1 = edited(
        [](juce::DynamicObject& root)
        {
            root.setProperty("formatVersion", 1);
            root.removeProperty("stepCount");
            for (auto& channel : *root.getProperty("channels").getArray())
            {
                channel.getDynamicObject()->getProperty("steps").getArray()->removeRange(16, 48);
            }
        });

    const auto result = load(v1);

    INFO(result.error);
    REQUIRE(result.project.has_value());
    const auto project = result.project.value_or(beatrix::Project{});
    CHECK(project.stepCount() == 16);
    CHECK(project.channelCount() == beatrix::Project::maxChannels);
}

TEST_CASE("version_1_file_needs_16_steps_per_channel")
{
    // The migration reads exactly the layout version 1 had.
    checkRejected(edited([](juce::DynamicObject& root) { root.setProperty("formatVersion", 1); }), "channels[0].steps");
}

TEST_CASE("wrong_step_or_channel_count_is_rejected")
{
    checkRejected(
        edited([](juce::DynamicObject& root) { firstChannel(root).getProperty("steps").getArray()->removeLast(); }),
        "channels[0].steps");
    checkRejected(
        edited([](juce::DynamicObject& root) { firstChannel(root).getProperty("steps").getArray()->add(true); }),
        "channels[0].steps");
    checkRejected(
        edited([](juce::DynamicObject& root) { firstChannel(root).getProperty("steps").getArray()->set(3, 1); }),
        "channels[0].steps");
    checkRejected(edited([](juce::DynamicObject& root) { root.getProperty("channels").getArray()->clear(); }),
                  "channels");
    checkRejected(edited(
                      [](juce::DynamicObject& root)
                      {
                          auto* channels = root.getProperty("channels").getArray();
                          channels->add(channels->getFirst());
                      }),
                  "channels");
}

TEST_CASE("out_of_range_values_are_clamped")
{
    const auto json = edited(
        [](juce::DynamicObject& root)
        {
            root.setProperty("tempo", 1.0e300);
            root.setProperty("extra", "ignored");
            auto& synth = child(firstChannel(root), "synth");
            synth.setProperty("note", juce::int64{5000000000});
            synth.setProperty("gainDb", -1.0e300);
            synth.setProperty("cutoffHz", juce::int64{5000000000});
            synth.setProperty("attackMs", 3); // a whole number is a valid number
            child(firstChannel(root), "sampler").setProperty("pitch", -100);
        });

    const auto result = load(json);

    INFO(result.error);
    REQUIRE(result.project.has_value());
    const auto project = result.project.value_or(beatrix::Project{});
    CHECK(project.tempo() == beatrix::Project::maxTempo);
    CHECK(project.channel(0).synth().note == 127);
    CHECK(project.channel(0).synth().gainDb == beatrix::minGainDb);
    CHECK(project.channel(0).synth().attackMs == 3.0F);
    CHECK(project.channel(0).synth().cutoffHz == 20000.0F);
    CHECK(project.channel(0).sampler().pitchSemitones == beatrix::minPitchSemitones);
}

TEST_CASE("relative_sample_paths_resolve_against_the_project_file")
{
    const auto json = edited([](juce::DynamicObject& root)
                             { child(firstChannel(root), "sampler").setProperty("samplePath", "../kit/snare.wav"); });

    const auto result = load(json);

    INFO(result.error);
    REQUIRE(result.project.has_value());
    const auto project = result.project.value_or(beatrix::Project{});
    const auto expected = projectDirectory().getSiblingFile("kit").getChildFile("snare.wav");
    CHECK(project.channel(0).sampler().samplePath == expected.getFullPathName());
    CHECK(project.channel(1).sampler().samplePath.isEmpty());
}

TEST_CASE("missing_sample_loads_silent_with_a_warning")
{
    beatrix::Project project;
    const auto present = projectDirectory().getChildFile("kick.wav");
    const auto missing = projectDirectory().getChildFile("gone.wav");
    project.channel(2).setSampler({.samplePath = present.getFullPathName(), .gainDb = 0.0F});
    project.channel(0).setName("Hat");
    project.channel(0).setSampler({.samplePath = missing.getFullPathName(), .gainDb = 0.0F});

    const auto result = beatrix::loadProjectJson(beatrix::saveProjectJson(project, projectFile()), projectFile(),
                                                 [&present](const juce::File& file) { return file == present; });

    REQUIRE(result.project.has_value());
    // The path is kept, so saving again does not lose it; the sample just cannot be loaded.
    CHECK(result.project.value_or(beatrix::Project{}) == project);
    REQUIRE(result.warnings.size() == 1);
    CHECK(result.warnings.joinIntoString("\n") == "Channel 1 (Hat): sample not found: " + missing.getFullPathName());
}
