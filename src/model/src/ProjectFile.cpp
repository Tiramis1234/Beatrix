#include <beatrix/model/ProjectFile.h>

namespace beatrix
{
namespace
{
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
    switch (waveform)
    {
    case Waveform::sine:
        return "sine";
    case Waveform::square:
        return "square";
    case Waveform::triangle:
        return "triangle";
    case Waveform::saw:
        break;
    }
    return "saw";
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

juce::var samplerToVar(const SamplerParams& sampler, const juce::File& projectFile)
{
    auto object = juce::DynamicObject::Ptr(new juce::DynamicObject());
    object->setProperty("samplePath", portableSamplePath(sampler.samplePath, projectFile));
    object->setProperty("gainDb", sampler.gainDb);
    return object.get();
}

juce::var synthToVar(const SynthParams& synth)
{
    auto object = juce::DynamicObject::Ptr(new juce::DynamicObject());
    object->setProperty("waveform", waveformName(synth.waveform));
    object->setProperty("attackMs", synth.attackMs);
    object->setProperty("decayMs", synth.decayMs);
    object->setProperty("sustain", synth.sustain);
    object->setProperty("releaseMs", synth.releaseMs);
    object->setProperty("cutoffHz", synth.cutoffHz);
    object->setProperty("resonance", synth.resonance);
    object->setProperty("gainDb", synth.gainDb);
    object->setProperty("note", synth.note);
    return object.get();
}

juce::var mixerToVar(const MixerTrack& track)
{
    auto object = juce::DynamicObject::Ptr(new juce::DynamicObject());
    object->setProperty("volumeDb", track.volumeDb);
    object->setProperty("pan", track.pan);
    object->setProperty("mute", track.mute);
    object->setProperty("solo", track.solo);
    return object.get();
}

juce::var channelToVar(const Channel& channel, const juce::File& projectFile)
{
    auto object = juce::DynamicObject::Ptr(new juce::DynamicObject());
    object->setProperty("name", channel.name());
    object->setProperty("instrument", instrumentName(channel.instrument()));
    object->setProperty("steps", stepsToVar(channel.pattern()));
    object->setProperty("sampler", samplerToVar(channel.sampler(), projectFile));
    object->setProperty("synth", synthToVar(channel.synth()));
    object->setProperty("mixer", mixerToVar(channel.mixer()));
    return object.get();
}
} // namespace

juce::String saveProjectJson(const Project& project, const juce::File& projectFile)
{
    juce::Array<juce::var> channels;
    for (int index = 0; index < project.channelCount(); ++index)
    {
        channels.add(channelToVar(project.channel(index), projectFile));
    }

    auto root = juce::DynamicObject::Ptr(new juce::DynamicObject());
    root->setProperty("formatVersion", projectFormatVersion);
    root->setProperty("tempo", project.tempo());
    root->setProperty("master", mixerToVar(project.master()));
    root->setProperty("channels", channels);
    return juce::JSON::toString(juce::var(root.get()));
}
} // namespace beatrix
