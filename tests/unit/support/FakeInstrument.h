#pragma once

#include <beatrix/engine/Instrument.h>
#include <beatrix/model/Channel.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>
#include <ostream>
#include <vector>

namespace beatrix::test
{
// Records every call the engine makes, with the number of samples it had rendered at that moment, and adds a
// constant level to both channels of the samples it renders.
class FakeInstrument final : public Instrument
{
public:
    enum class Call : std::uint8_t
    {
        update,
        noteOn,
        noteOff,
        render,
        reset
    };

    struct Note
    {
        bool on;
        std::int64_t sample; // rendered samples since the last clearRecording()
        bool operator==(const Note&) const = default;

        // Lets Catch2 show the notes when a comparison fails.
        friend std::ostream& operator<<(std::ostream& stream, const Note& note)
        {
            return stream << (note.on ? "on@" : "off@") << note.sample;
        }
    };

    struct Segment
    {
        std::int64_t position; // rendered samples before this call
        int start;             // first sample in the buffer
        int length;
        bool operator==(const Segment&) const = default;

        friend std::ostream& operator<<(std::ostream& stream, const Segment& segment)
        {
            return stream << "{position " << segment.position << ", start " << segment.start << ", length "
                          << segment.length << "}";
        }
    };

    explicit FakeInstrument(float outputLevel = 0.0F, bool* destroyedFlag = nullptr)
        : level(outputLevel), destroyed(destroyedFlag)
    {
    }

    FakeInstrument(const FakeInstrument&) = delete;
    FakeInstrument(FakeInstrument&&) = delete;
    FakeInstrument& operator=(const FakeInstrument&) = delete;
    FakeInstrument& operator=(FakeInstrument&&) = delete;

    ~FakeInstrument() override
    {
        if (destroyed != nullptr)
        {
            *destroyed = true;
        }
    }

    void prepare(double sampleRate, int maximumBlockSize) override
    {
        preparedSampleRate = sampleRate;
        preparedMaximumBlockSize = maximumBlockSize;
        ++prepareCalls;
    }

    void update(const Channel& channel) override
    {
        updates.push_back(channel);
        calls.push_back(Call::update);
    }

    void noteOn() override
    {
        notes.push_back({.on = true, .sample = rendered});
        calls.push_back(Call::noteOn);
    }

    void noteOff() override
    {
        notes.push_back({.on = false, .sample = rendered});
        calls.push_back(Call::noteOff);
    }

    void render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override
    {
        segments.push_back({.position = rendered, .start = startSample, .length = numSamples});
        calls.push_back(Call::render);
        for (int channel = 0; channel < 2; ++channel)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                buffer.addSample(channel, startSample + i, level);
            }
        }
        rendered += numSamples;
    }

    void reset() override
    {
        calls.push_back(Call::reset);
    }

    // Forgets what happened so far and starts counting samples from zero again; keeps what prepare() received.
    void clearRecording()
    {
        notes.clear();
        segments.clear();
        updates.clear();
        calls.clear();
        rendered = 0;
    }

    [[nodiscard]] std::vector<std::int64_t> noteOnSamples() const
    {
        return samplesOf(true);
    }

    [[nodiscard]] std::vector<std::int64_t> noteOffSamples() const
    {
        return samplesOf(false);
    }

    float level;
    bool* destroyed;
    std::int64_t rendered = 0;
    double preparedSampleRate = 0.0;
    int preparedMaximumBlockSize = 0;
    int prepareCalls = 0;
    std::vector<Note> notes;
    std::vector<Segment> segments;
    std::vector<Channel> updates;
    std::vector<Call> calls;

private:
    [[nodiscard]] std::vector<std::int64_t> samplesOf(bool on) const
    {
        std::vector<std::int64_t> samples;
        for (const Note& note : notes)
        {
            if (note.on == on)
            {
                samples.push_back(note.sample);
            }
        }
        return samples;
    }
};
} // namespace beatrix::test
