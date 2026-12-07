#include <beatrix/model/ProjectFile.h>

#include <array>
#include <cstddef>
#include <initializer_list>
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

juce::var stepsToVar(const Pattern& pattern)
{
    juce::Array<juce::var> steps;
    for (int step = 0; step < stepsPerPattern; ++step)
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
    return makeObject(
        {{"samplePath", portableSamplePath(sampler.samplePath, projectFile)}, {"gainDb", sampler.gainDb}});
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
                                  {"tempo", project.tempo()}, // GCOVR_EXCL_LINE: holds only an unwinding block
                                  {"master", mixerToVar(project.master())},
                                  {"channels", channels}});
    // GCOVR_EXCL_BR_STOP
    return juce::JSON::toString(root);
}
} // namespace beatrix
