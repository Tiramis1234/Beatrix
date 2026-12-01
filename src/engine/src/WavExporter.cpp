#include <beatrix/engine/WavExporter.h>

#include <beatrix/engine/Engine.h>
#include <beatrix/engine/InstrumentFactory.h>
#include <beatrix/engine/SamplerInstrument.h>
#include <beatrix/engine/StepClock.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Pattern.h>

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int blockSize = 512;
constexpr int channels = 2;
constexpr int bitsPerSample = 24;
constexpr double maxTailSeconds = 5.0;
// The tail ends at the first block whose peak is below this.
const float silenceThreshold = juce::Decibels::decibelsToGain(-90.0F);

// Writes to a stream the exporter does not own; JUCE's WAV writer deletes the stream it is given.
class BorrowedStream final : public juce::OutputStream
{
public:
    explicit BorrowedStream(juce::OutputStream& target) : target(target)
    {
    }

    void flush() override
    {
        target.flush();
    }

    bool setPosition(juce::int64 newPosition) override
    {
        return target.setPosition(newPosition);
    }

    juce::int64 getPosition() override
    {
        return target.getPosition();
    }

    bool write(const void* data, size_t numBytes) override
    {
        return target.write(data, numBytes);
    }

private:
    juce::OutputStream& target;
};

// The project without any active step, so the notes that are playing finish but none starts.
Project withoutSteps(Project project)
{
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        for (int step = 0; step < stepsPerPattern; ++step)
        {
            project.channel(channel).pattern().setStep(step, false);
        }
    }
    return project;
}

// The sample where step loops × 16 starts, as the engine's StepClock places it.
std::int64_t loopEnd(double sampleRate, double tempo, int loops)
{
    StepClock clock;
    clock.prepare(sampleRate);
    clock.setTempo(tempo);
    std::array<StepEvent, stepsPerPattern> events{};
    const int stepsToEnd = loops * stepsPerPattern;
    int stepsSeen = 0;
    for (std::int64_t blockStart = 0;; blockStart += blockSize)
    {
        const int count = clock.advance(blockSize, events);
        for (int i = 0; i < count; ++i)
        {
            if (stepsSeen == stepsToEnd)
            {
                return blockStart + events.at(static_cast<std::size_t>(i)).sampleOffset;
            }
            ++stepsSeen;
        }
    }
}
} // namespace

WavExporter::WavExporter(Project project, std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> samples,
                         WavExportSettings settings)
    : project(std::move(project)), samples(std::move(samples)), settings(settings)
{
}

bool WavExporter::run(juce::OutputStream& out, const std::function<bool(float progress)>& onProgress)
{
    (void)onProgress;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<BorrowedStream>(out);
    const auto writer = juce::WavAudioFormat().createWriterFor(stream, juce::AudioFormatWriterOptions{}
                                                                           .withSampleRate(settings.sampleRate)
                                                                           .withNumChannels(channels)
                                                                           .withBitsPerSample(bitsPerSample));

    Engine engine;
    engine.prepare(settings.sampleRate, blockSize);
    engine.setProject(project);
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        const auto index = static_cast<std::size_t>(channel);
        if (project.channel(channel).instrument() == InstrumentType::sampler)
        {
            auto sampler = std::make_unique<SamplerInstrument>();
            sampler->setSample(index < samples.size() ? samples.at(index) : nullptr);
            engine.setInstrument(channel, std::move(sampler));
        }
        else
        {
            engine.setInstrument(channel, createInstrument(project.channel(channel)));
        }
    }
    engine.play();

    juce::AudioBuffer<float> buffer(channels, blockSize);
    const std::int64_t end = loopEnd(settings.sampleRate, project.tempo(), settings.loops);
    for (std::int64_t position = 0; position < end; position += blockSize)
    {
        const auto samplesInBlock = static_cast<int>(std::min<std::int64_t>(blockSize, end - position));
        engine.render(buffer, samplesInBlock);
        writer->writeFromAudioSampleBuffer(buffer, 0, samplesInBlock);
    }

    // The tail: the next loop starts silent, and blocks are kept until one is below -90 dB or 5 s have passed.
    engine.setProject(withoutSteps(project));
    const std::int64_t tailEnd = end + static_cast<std::int64_t>(settings.sampleRate * maxTailSeconds);
    for (std::int64_t position = end; position < tailEnd; position += blockSize)
    {
        const auto samplesInBlock = static_cast<int>(std::min<std::int64_t>(blockSize, tailEnd - position));
        engine.render(buffer, samplesInBlock);
        if (buffer.getMagnitude(0, samplesInBlock) < silenceThreshold)
        {
            break;
        }
        writer->writeFromAudioSampleBuffer(buffer, 0, samplesInBlock);
    }
    return true;
}
} // namespace beatrix
