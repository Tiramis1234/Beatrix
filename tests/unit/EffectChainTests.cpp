#include <beatrix/engine/Effect.h>
#include <beatrix/engine/EffectChain.h>
#include <beatrix/engine/MixerTrackProcessor.h>
#include <beatrix/model/MixerTrack.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <memory>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int blockSize = 256;

// Adds a constant to every sample it is given.
class OffsetEffect : public beatrix::Effect
{
public:
    explicit OffsetEffect(float amount) : offset(amount)
    {
    }

    void prepare(double /*sampleRate*/, int /*maxBlockSize*/) override
    {
    }

    void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override
    {
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            for (int i = startSample; i < startSample + numSamples; ++i)
            {
                buffer.setSample(channel, i, buffer.getSample(channel, i) + offset);
            }
        }
    }

private:
    float offset;
};

// Multiplies every sample it is given by a constant.
class ScaleEffect : public beatrix::Effect
{
public:
    explicit ScaleEffect(float amount) : factor(amount)
    {
    }

    void prepare(double /*sampleRate*/, int /*maxBlockSize*/) override
    {
    }

    void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override
    {
        buffer.applyGain(startSample, numSamples, factor);
    }

private:
    float factor;
};

// What a RecordingEffect was called with.
struct Calls
{
    double preparedSampleRate = 0.0;
    int preparedBlockSize = 0;
    int prepareCount = 0;
    int processedStart = -1;
    int processedLength = -1;
};

// Writes down its calls into a Calls the test keeps, so the test can read them after the chain owns the effect.
class RecordingEffect : public beatrix::Effect
{
public:
    explicit RecordingEffect(Calls& target) : calls(&target)
    {
    }

    void prepare(double newSampleRate, int maxBlockSize) override
    {
        calls->preparedSampleRate = newSampleRate;
        calls->preparedBlockSize = maxBlockSize;
        ++calls->prepareCount;
    }

    void process(juce::AudioBuffer<float>& /*buffer*/, int startSample, int numSamples) override
    {
        calls->processedStart = startSample;
        calls->processedLength = numSamples;
    }

private:
    Calls* calls;
};

juce::AudioBuffer<float> filledBuffer(int numSamples, float value)
{
    juce::AudioBuffer<float> buffer(2, numSamples);
    juce::FloatVectorOperations::fill(buffer.getWritePointer(0), value, numSamples);
    juce::FloatVectorOperations::fill(buffer.getWritePointer(1), value, numSamples);
    return buffer;
}

// A buffer whose samples all differ, so any change to any one of them shows.
juce::AudioBuffer<float> rampBuffer(int numSamples)
{
    juce::AudioBuffer<float> buffer(2, numSamples);
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            buffer.setSample(channel, i,
                             (static_cast<float>(i) / static_cast<float>(numSamples)) -
                                 (0.3F * static_cast<float>(channel)));
        }
    }
    return buffer;
}

// True when both channels hold exactly value in [start, end).
bool hasLevel(const juce::AudioBuffer<float>& buffer, int start, int end, float value)
{
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = start; i < end; ++i)
        {
            if (buffer.getSample(channel, i) != value)
            {
                return false;
            }
        }
    }
    return true;
}

bool sameSamples(const juce::AudioBuffer<float>& left, const juce::AudioBuffer<float>& right)
{
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = 0; i < left.getNumSamples(); ++i)
        {
            if (left.getSample(channel, i) != right.getSample(channel, i))
            {
                return false;
            }
        }
    }
    return true;
}
} // namespace

TEST_CASE("empty_chain_leaves_signal_unchanged", "[effects]")
{
    beatrix::EffectChain chain;
    chain.prepare(sampleRate, blockSize);
    auto buffer = rampBuffer(blockSize);
    const auto original = rampBuffer(blockSize);

    chain.process(buffer, 0, blockSize);

    CHECK(sameSamples(buffer, original));
}

TEST_CASE("effects_run_in_order", "[effects]")
{
    // (0.5 + 1) * 2 = 3, while the other order would give 0.5 * 2 + 1 = 2.
    beatrix::EffectChain chain;
    chain.add(std::make_unique<OffsetEffect>(1.0F));
    chain.add(std::make_unique<ScaleEffect>(2.0F));
    chain.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(blockSize, 0.5F);

    chain.process(buffer, 0, blockSize);

    CHECK(hasLevel(buffer, 0, blockSize, 3.0F));
}

TEST_CASE("every_effect_gets_the_block_range", "[effects]")
{
    Calls first;
    Calls second;
    beatrix::EffectChain chain;
    chain.add(std::make_unique<RecordingEffect>(first));
    chain.add(std::make_unique<RecordingEffect>(second));
    chain.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(blockSize, 0.5F);

    chain.process(buffer, 16, 100);

    CHECK(first.processedStart == 16);
    CHECK(first.processedLength == 100);
    CHECK(second.processedStart == 16);
    CHECK(second.processedLength == 100);
}

TEST_CASE("prepare_reaches_every_effect", "[effects]")
{
    Calls first;
    Calls second;
    beatrix::EffectChain chain;
    chain.add(std::make_unique<RecordingEffect>(first));
    chain.add(std::make_unique<RecordingEffect>(second));

    chain.prepare(sampleRate, blockSize);

    CHECK(first.prepareCount == 1);
    CHECK(first.preparedSampleRate == sampleRate);
    CHECK(first.preparedBlockSize == blockSize);
    CHECK(second.prepareCount == 1);
    CHECK(second.preparedSampleRate == sampleRate);
    CHECK(second.preparedBlockSize == blockSize);
}

TEST_CASE("size_counts_the_added_effects", "[effects]")
{
    beatrix::EffectChain chain;
    CHECK(chain.size() == 0);

    chain.add(std::make_unique<OffsetEffect>(1.0F));
    chain.add(std::make_unique<ScaleEffect>(2.0F));

    CHECK(chain.size() == 2);
}

TEST_CASE("chain_runs_before_volume", "[effects]")
{
    // At -6 dB the offset is scaled too, (0.5 + 1) * g; after the volume it would be 0.5 * g + 1.
    beatrix::MixerTrack track;
    track.volumeDb = -6.0F;
    beatrix::MixerTrackProcessor processor(false);
    processor.effects().add(std::make_unique<OffsetEffect>(1.0F));
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(blockSize, 0.5F);

    processor.process(buffer, 0, blockSize, track);

    const float gain = juce::Decibels::decibelsToGain(-6.0F);
    CHECK(buffer.getSample(0, 0) == Catch::Approx(1.5F * gain));
    CHECK(buffer.getSample(1, blockSize - 1) == Catch::Approx(1.5F * gain));
}

TEST_CASE("chain_runs_before_pan", "[effects]")
{
    // Hard left: the right channel is silent, so an offset added after the pan would still be heard there.
    beatrix::MixerTrack track;
    track.pan = -1.0F;
    beatrix::MixerTrackProcessor processor;
    processor.effects().add(std::make_unique<OffsetEffect>(1.0F));
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(blockSize, 0.5F);

    processor.process(buffer, 0, blockSize, track);

    CHECK(buffer.getSample(1, 0) == Catch::Approx(0.0F).margin(1e-6));
    CHECK(buffer.getSample(0, 0) == Catch::Approx(1.5F));
}

TEST_CASE("mixer_track_runs_its_chain_on_the_block_range_only", "[effects]")
{
    Calls calls;
    beatrix::MixerTrackProcessor processor(false);
    processor.effects().add(std::make_unique<RecordingEffect>(calls));
    processor.prepare(sampleRate, blockSize);
    auto buffer = filledBuffer(blockSize, 0.5F);

    processor.process(buffer, 32, 64, beatrix::MixerTrack{});

    CHECK(calls.processedStart == 32);
    CHECK(calls.processedLength == 64);
}

TEST_CASE("mixer_track_prepares_its_effects", "[effects]")
{
    Calls calls;
    beatrix::MixerTrackProcessor processor;
    processor.effects().add(std::make_unique<RecordingEffect>(calls));

    processor.prepare(sampleRate, blockSize);

    CHECK(calls.prepareCount == 1);
    CHECK(calls.preparedSampleRate == sampleRate);
    CHECK(calls.preparedBlockSize == blockSize);
}
