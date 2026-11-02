#include <beatrix/engine/StepClock.h>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace
{
struct Step
{
    std::int64_t sample; // since reset()
    int step;
    bool operator==(const Step&) const = default;
};

// Renders totalSamples in blocks of blockSize and returns every step start with its absolute sample.
std::vector<Step> render(beatrix::StepClock& clock, std::int64_t totalSamples, int blockSize)
{
    std::vector<Step> steps;
    std::array<beatrix::StepEvent, 16> events{};
    for (std::int64_t blockStart = 0; blockStart < totalSamples; blockStart += blockSize)
    {
        const auto samples = static_cast<int>(std::min<std::int64_t>(blockSize, totalSamples - blockStart));
        const int count = clock.advance(samples, events);
        for (int i = 0; i < count; ++i)
        {
            const auto& event = events.at(static_cast<std::size_t>(i));
            steps.push_back({blockStart + event.sampleOffset, event.step});
        }
    }
    return steps;
}

std::vector<std::int64_t> samplesOf(const std::vector<Step>& steps)
{
    std::vector<std::int64_t> samples;
    for (const auto& step : steps)
    {
        samples.push_back(step.sample);
    }
    return samples;
}
} // namespace

TEST_CASE("first_step_starts_at_sample_zero")
{
    beatrix::StepClock clock;
    clock.prepare(44100.0);
    clock.setTempo(120.0);

    std::array<beatrix::StepEvent, 16> events{};
    const int count = clock.advance(512, events);

    REQUIRE(count == 1);
    CHECK(events[0].sampleOffset == 0);
    CHECK(events[0].step == 0);
}

TEST_CASE("step_length_matches_tempo_and_sample_rate")
{
    beatrix::StepClock clock;

    // 120 BPM at 48 kHz: a 1/16 step is 48000 * 60 / 120 / 4 = 6000 samples.
    clock.prepare(48000.0);
    clock.setTempo(120.0);
    CHECK(samplesOf(render(clock, 20000, 20000)) == std::vector<std::int64_t>{0, 6000, 12000, 18000});

    // 120 BPM at 44.1 kHz: 5512.5 samples; a step starts on the first sample at or after its exact start.
    clock.prepare(44100.0);
    clock.setTempo(120.0);
    CHECK(samplesOf(render(clock, 20000, 20000)) == std::vector<std::int64_t>{0, 5513, 11025, 16538});

    // 100 BPM at 48 kHz: 7200 samples.
    clock.prepare(48000.0);
    clock.setTempo(100.0);
    CHECK(samplesOf(render(clock, 20000, 20000)) == std::vector<std::int64_t>{0, 7200, 14400});
}
