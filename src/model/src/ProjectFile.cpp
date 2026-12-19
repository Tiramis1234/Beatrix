#include <beatrix/model/ProjectFile.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <utility>

namespace beatrix
{
namespace
{
using Property = std::pair<juce::Identifier, juce::var>;

// A JSON object with the properties in this order.
juce::var makeObject(std::initializer_list<Property> properties)
{
    // GCOVR_EXCL_BR_START: the null check of the pointer and the exception path of new, which no test can reach
    const juce::DynamicObject::Ptr object(new juce::DynamicObject());
    // GCOVR_EXCL_BR_STOP
    for (const auto& [name, value] : properties)
    {
        object->setProperty(name, value);
    }
    return object.get();
}

// The steps beyond the project's step count are saved too, so shortening and lengthening the pattern loses nothing.
juce::var stepsToVar(const Pattern& pattern)
{
    juce::Array<juce::var> steps;
    for (int step = 0; step < maxStepsPerPattern; ++step)
    {
        steps.add(pattern.isStepOn(step));
    }
    return steps;
}

// Enums are written by name, so reordering them cannot change what a saved file means.
juce::String instrumentName(InstrumentType type)
{
    return type == InstrumentType::synth ? "synth" : "sampler";
}

juce::String waveformName(Waveform waveform)
{
    // In the order of the Waveform enumerators.
    static constexpr std::array names{"sine", "saw", "square", "triangle"};
    return names.at(static_cast<std::size_t>(waveform));
}

// Relative to the project's directory, with '/' on every platform so the project can move between systems. JUCE
// returns the absolute path when there is no common root (another drive on Windows). An empty or already relative
// path is kept as it is: juce::File only takes absolute paths.
juce::String portableSamplePath(const juce::String& samplePath, const juce::File& projectFile)
{
    if (!juce::File::isAbsolutePath(samplePath))
    {
        return samplePath;
    }
    return juce::File(samplePath).getRelativePathFrom(projectFile.getParentDirectory()).replaceCharacter('\\', '/');
}

// GCOVR_EXCL_BR_START: these functions have no branches of their own; GCC adds unwinding paths that destroy a
// partly built property list, taken only when an allocation throws, which no test can cause
juce::var samplerToVar(const SamplerParams& sampler, const juce::File& projectFile)
{
    return makeObject({{"samplePath", portableSamplePath(sampler.samplePath, projectFile)},
                       {"gainDb", sampler.gainDb},
                       {"pitch", sampler.pitchSemitones}});
}

juce::var synthToVar(const SynthParams& synth)
{
    return makeObject({{"waveform", waveformName(synth.waveform)},
                       {"attackMs", synth.attackMs},
                       {"decayMs", synth.decayMs},
                       {"sustain", synth.sustain},
                       {"releaseMs", synth.releaseMs},
                       {"cutoffHz", synth.cutoffHz},
                       {"resonance", synth.resonance},
                       {"gainDb", synth.gainDb},
                       {"note", synth.note}});
}

juce::var mixerToVar(const MixerTrack& track)
{
    return makeObject({{"volumeDb", track.volumeDb}, {"pan", track.pan}, {"mute", track.mute}, {"solo", track.solo}});
}

juce::var channelToVar(const Channel& channel, const juce::File& projectFile)
{
    return makeObject({{"name", channel.name()},
                       {"instrument", instrumentName(channel.instrument())},
                       {"steps", stepsToVar(channel.pattern())},
                       {"sampler", samplerToVar(channel.sampler(), projectFile)},
                       {"synth", synthToVar(channel.synth())},
                       {"mixer", mixerToVar(channel.mixer())}});
}
// GCOVR_EXCL_BR_STOP

// Reading. Every function throws InvalidProject, so loadProjectJson returns either a whole project or none.
struct InvalidProject
{
    juce::String message;
};

[[noreturn]] void failAt(const juce::String& path)
{
    throw InvalidProject{"The project file has a missing or invalid value: " + path};
}

// A value together with its place in the file, such as "channels[2].synth.note", for the error message.
struct Node
{
    juce::var value;
    juce::String path;
};

Node member(const Node& node, const char* name)
{
    const auto path = node.path.isEmpty()
                          ? juce::String(name)
                          : node.path + "." + name; // GCOVR_EXCL_BR_LINE: only unwinding paths of the temporary strings
    const auto* object = node.value.getDynamicObject();
    if (object == nullptr)
    {
        failAt(node.path);
    }
    if (!object->hasProperty(name))
    {
        failAt(path);
    }
    return {.value = object->getProperty(name), .path = path};
}

const juce::Array<juce::var>& readArray(const Node& node)
{
    const auto* elements = node.value.getArray();
    if (elements == nullptr)
    {
        failAt(node.path);
    }
    return *elements;
}

bool readBool(const Node& node)
{
    if (!node.value.isBool())
    {
        failAt(node.path);
    }
    return static_cast<bool>(node.value);
}

juce::String readString(const Node& node)
{
    if (!node.value.isString())
    {
        failAt(node.path);
    }
    return node.value.toString();
}

double readDouble(const Node& node)
{
    if (!node.value.isInt() && !node.value.isInt64() && !node.value.isDouble())
    {
        failAt(node.path);
    }
    return static_cast<double>(node.value);
}

// The model's setters clamp to the valid ranges; this only keeps the conversion to float defined.
float readFloat(const Node& node)
{
    constexpr auto limit = static_cast<double>(std::numeric_limits<float>::max());
    return static_cast<float>(std::clamp(readDouble(node), -limit, limit));
}

// As readFloat, for whole numbers.
int readInt(const Node& node)
{
    if (!node.value.isInt() && !node.value.isInt64())
    {
        failAt(node.path);
    }
    constexpr juce::int64 lowest = std::numeric_limits<int>::min();
    constexpr juce::int64 highest = std::numeric_limits<int>::max();
    return static_cast<int>(std::clamp(static_cast<juce::int64>(node.value), lowest, highest));
}

InstrumentType readInstrument(const Node& node)
{
    const auto name = readString(node);
    for (const auto type : {InstrumentType::sampler, InstrumentType::synth})
    {
        if (name == instrumentName(type))
        {
            return type;
        }
    }
    failAt(node.path);
}

Waveform readWaveform(const Node& node)
{
    const auto name = readString(node);
    for (const auto waveform : {Waveform::sine, Waveform::saw, Waveform::square, Waveform::triangle})
    {
        if (name == waveformName(waveform))
        {
            return waveform;
        }
    }
    failAt(node.path);
}

MixerTrack readMixer(const Node& node)
{
    return {.volumeDb = readFloat(member(node, "volumeDb")),
            .pan = readFloat(member(node, "pan")),
            .mute = readBool(member(node, "mute")),
            .solo = readBool(member(node, "solo"))};
}

// The reverse of portableSamplePath.
juce::String resolvedSamplePath(const juce::String& samplePath, const juce::File& projectFile)
{
    if (samplePath.isEmpty())
    {
        return samplePath;
    }
    return projectFile.getParentDirectory().getChildFile(samplePath).getFullPathName();
}

// Files saved before the pitch existed (#179) have no "pitch" and play the sample unpitched.
SamplerParams readSampler(const Node& node, const juce::File& projectFile)
{
    return {.samplePath = resolvedSamplePath(readString(member(node, "samplePath")), projectFile),
            .gainDb = readFloat(member(node, "gainDb")),
            .pitchSemitones = node.value.hasProperty("pitch") ? readFloat(member(node, "pitch")) : 0.0F};
}

SynthParams readSynth(const Node& node)
{
    return {.waveform = readWaveform(member(node, "waveform")),
            .attackMs = readFloat(member(node, "attackMs")),
            .decayMs = readFloat(member(node, "decayMs")),
            .sustain = readFloat(member(node, "sustain")),
            .releaseMs = readFloat(member(node, "releaseMs")),
            .cutoffHz = readFloat(member(node, "cutoffHz")),
            .resonance = readFloat(member(node, "resonance")),
            .gainDb = readFloat(member(node, "gainDb")),
            .note = readInt(member(node, "note"))};
}

// What a pattern had in files of format version 1, before the step count.
constexpr int version1 = 1;
constexpr int version1StepsPerPattern = 16;

void readSteps(const Node& node, Pattern& pattern, int stepsInFile)
{
    const auto& steps = readArray(node);
    if (steps.size() != stepsInFile)
    {
        failAt(node.path);
    }
    for (int step = 0; step < stepsInFile; ++step)
    {
        pattern.setStep(step, readBool({.value = steps.getUnchecked(step), .path = node.path}));
    }
}

void readChannel(const Node& node, const juce::File& projectFile, int stepsInFile, Channel& channel)
{
    const auto name = member(node, "name");
    if (!channel.setName(readString(name)))
    {
        failAt(name.path);
    }
    channel.setInstrument(readInstrument(member(node, "instrument")));
    readSteps(member(node, "steps"), channel.pattern(), stepsInFile);
    channel.setSampler(readSampler(member(node, "sampler"), projectFile));
    channel.setSynth(readSynth(member(node, "synth")));
    channel.setMixer(readMixer(member(node, "mixer")));
}

// The format version of the file, when this Beatrix reads it.
int readFormatVersion(const Node& root)
{
    const int version = readInt(member(root, "formatVersion"));
    if (version > projectFormatVersion)
    {
        throw InvalidProject{"The project was saved by a newer Beatrix (format version " + juce::String(version) + ")"};
    }
    if (version < version1)
    {
        throw InvalidProject{"The project has an unknown format version " + juce::String(version)};
    }
    return version;
}

Project readProject(const Node& root, const juce::File& projectFile)
{
    // First, because a newer format may differ in everything else.
    const int version = readFormatVersion(root);

    Project project;
    // Version 1 has no step count and every pattern has 16 steps, which is the project's default length.
    if (version > version1)
    {
        const auto stepCount = member(root, "stepCount");
        if (!project.setStepCount(readInt(stepCount)))
        {
            failAt(stepCount.path);
        }
    }
    const int stepsInFile = version == version1 ? version1StepsPerPattern : maxStepsPerPattern;
    project.setTempo(readDouble(member(root, "tempo")));
    project.setMaster(readMixer(member(root, "master")));

    const auto channelsNode = member(root, "channels");
    const auto& channels = readArray(channelsNode);
    if (channels.isEmpty() || channels.size() > Project::maxChannels)
    {
        failAt(channelsNode.path);
    }
    while (project.channelCount() > channels.size())
    {
        project.removeChannel(project.channelCount() - 1);
    }
    for (int index = 0; index < channels.size(); ++index)
    {
        const Node channel{.value = channels.getUnchecked(index),
                           .path = "channels[" + juce::String(index) +
                                   "]"}; // GCOVR_EXCL_BR_LINE: unwinding paths of the temporary strings
        readChannel(channel, projectFile, stepsInFile, project.channel(index));
    }
    return project;
}

Node parseRoot(const juce::String& json)
{
    juce::var root;
    const auto parsed = juce::JSON::parse(json, root);
    // JUCE accepts an empty text and ignores whatever follows the object, so both are checked here.
    if (parsed.failed() || root.getDynamicObject() == nullptr ||
        !json.trimEnd().endsWithChar('}')) // GCOVR_EXCL_BR_LINE: unwinding path of the trimmed copy
    {
        throw InvalidProject{"The file is not a Beatrix project: it is not valid JSON"};
    }
    return {.value = root, .path = {}};
}

juce::StringArray missingSampleWarnings(const Project& project,
                                        const std::function<bool(const juce::File&)>& fileExists)
{
    juce::StringArray warnings;
    for (int index = 0; index < project.channelCount(); ++index)
    {
        const auto& channel = project.channel(index);
        const auto& path = channel.sampler().samplePath;
        if (path.isNotEmpty() &&
            !fileExists(juce::File(path))) // GCOVR_EXCL_BR_LINE: unwinding path of the temporary File
        {
            warnings.add("Channel " + juce::String(index + 1) + " (" + channel.name() + "): sample not found: " + path);
        }
    }
    return warnings;
} // GCOVR_EXCL_LINE: cleanup of warnings, reached only by an exception
} // namespace

juce::String saveProjectJson(const Project& project, const juce::File& projectFile)
{
    juce::Array<juce::var> channels;
    for (int index = 0; index < project.channelCount(); ++index)
    {
        channels.add(channelToVar(project.channel(index), projectFile));
    }

    // GCOVR_EXCL_BR_START: unwinding paths of the property list, as above
    const auto root = makeObject({{"formatVersion", projectFormatVersion},
                                  {"stepCount", project.stepCount()},
                                  {"tempo", project.tempo()}, // GCOVR_EXCL_LINE: holds only an unwinding block
                                  {"master", mixerToVar(project.master())},
                                  {"channels", channels}});
    // GCOVR_EXCL_BR_STOP
    return juce::JSON::toString(root);
}

ProjectLoadResult loadProjectJson(const juce::String& json, const juce::File& projectFile,
                                  const std::function<bool(const juce::File&)>& fileExists)
{
    ProjectLoadResult result;
    try
    {
        result.project = readProject(parseRoot(json), projectFile);
    }
    catch (const InvalidProject& invalid) // GCOVR_EXCL_BR_LINE: no other exception type can arrive here
    {
        result.error = invalid.message;
        return result;
    }
    result.warnings = missingSampleWarnings(*result.project, fileExists);
    return result;
} // GCOVR_EXCL_LINE: cleanup of result, reached only by an exception
} // namespace beatrix
