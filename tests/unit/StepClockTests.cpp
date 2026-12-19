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
            steps.push_back({.sample = blockStart + event.sampleOffset, .step = event.step});
        }
    }
    return steps;
}

std::vector<std::int64_t> samplesOf(const std::vector<Step>& steps)
{
    std::vector<std::int64_t> samples;
    samples.reserve(steps.size());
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

TEST_CASE("steps_are_identical_for_any_block_size")
{
    for (const double sampleRate : {44100.0, 48000.0})
    {
        for (const double bpm : {120.0, 133.7})
        {
            beatrix::StepClock reference;
            reference.prepare(sampleRate);
            reference.setTempo(bpm);
            const auto totalSamples = static_cast<std::int64_t>(sampleRate) * 10;
            const auto expected = render(reference, totalSamples, 1);
            REQUIRE(expected.size() > 16);

            for (const int blockSize : {64, 441, 512, 4096, 8192})
            {
                beatrix::StepClock clock;
                clock.prepare(sampleRate);
                clock.setTempo(bpm);
                CHECK(render(clock, totalSamples, blockSize) == expected);
            }
        }
    }
}

TEST_CASE("fractional_step_lengths_do_not_drift")
{
    // 133.7 BPM at 48 kHz: 5385.191... samples per step. Rounding each step would drift by many samples
    // over ten minutes; the accumulated position keeps every step within one sample of its exact start.
    constexpr double sampleRate = 48000.0;
    constexpr double bpm = 133.7;
    const double stepLength = sampleRate * 60.0 / bpm / 4.0;

    beatrix::StepClock clock;
    clock.prepare(sampleRate);
    clock.setTempo(bpm);
    const auto steps = render(clock, static_cast<std::int64_t>(sampleRate) * 600, 512);

    REQUIRE(steps.size() > 5000);
    for (std::size_t k = 0; k < steps.size(); ++k)
    {
        const double exactStart = static_cast<double>(k) * stepLength;
        const auto sample = static_cast<double>(steps[k].sample);
        CHECK(sample >= exactStart - 1e-6);
        CHECK(sample < exactStart + 1.0);
    }
}

TEST_CASE("tempo_change_applies_from_the_next_step")
{
    // 120 BPM at 48 kHz: 6000 samples per step; 240 BPM: 3000.
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);

    std::array<beatrix::StepEvent, 16> events{};
    REQUIRE(clock.advance(3000, events) == 1); // step 0 at sample 0; step 1 is due at 6000

    clock.setTempo(240.0);
    const auto steps = render(clock, 12000, 512); // samples 3000..15000

    // Step 1 keeps its start; the steps after it are 3000 samples apart.
    CHECK(samplesOf(steps) == std::vector<std::int64_t>{3000, 6000, 9000});
}

TEST_CASE("pattern_wraps_from_step_16_to_step_1")
{
    // 120 BPM at 48 kHz: 6000 samples per step, so 34 steps start in 34 * 6000 samples.
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);
    const auto steps = render(clock, std::int64_t{34} * 6000, 512);

    REQUIRE(steps.size() == 34);
    for (std::size_t i = 0; i < steps.size(); ++i)
    {
        CHECK(steps[i].step == static_cast<int>(i % 16));
    }
    CHECK(steps[15].step == 15);
    CHECK(steps[16].step == 0);
    CHECK(steps[16].sample == std::int64_t{16} * 6000);
}

TEST_CASE("reset_restarts_at_step_zero")
{
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);
    REQUIRE(render(clock, (std::int64_t{5} * 6000) + 1234, 512).size() == 6);

    clock.reset();

    std::array<beatrix::StepEvent, 16> events{};
    REQUIRE(clock.advance(7000, events) == 2);
    CHECK(events[0].sampleOffset == 0);
    CHECK(events[0].step == 0);
    CHECK(events[1].sampleOffset == 6000);
    CHECK(events[1].step == 1);
}

TEST_CASE("extra_steps_beyond_the_event_buffer_are_dropped")
{
    // 120 BPM at 48 kHz: four steps start in 24000 samples, but only two events fit.
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);

    std::array<beatrix::StepEvent, 2> events{};
    REQUIRE(clock.advance(24000, events) == 2);
    CHECK(events[0].sampleOffset == 0);
    CHECK(events[1].sampleOffset == 6000);

    // The clock kept counting: the next block starts with step 4.
    REQUIRE(clock.advance(6000, events) == 1);
    CHECK(events[0].sampleOffset == 0);
    CHECK(events[0].step == 4);
}

TEST_CASE("unprepared_clock_runs_at_44_1_khz_and_the_default_tempo")
{
    // 120 BPM at 44.1 kHz: 5512.5 samples per step.
    beatrix::StepClock clock;
    CHECK(samplesOf(render(clock, 12000, 12000)) == std::vector<std::int64_t>{0, 5513, 11025});
}

TEST_CASE("samples_per_step_rounds_up_to_the_sample_where_the_next_step_starts")
{
    CHECK(beatrix::StepClock::samplesPerStep(48000.0, 120.0) == 6000);
    CHECK(beatrix::StepClock::samplesPerStep(48000.0, 60.0) == 12000);
    // 5512.5 samples: the next step starts on sample 5513.
    CHECK(beatrix::StepClock::samplesPerStep(44100.0, 120.0) == 5513);
}

TEST_CASE("clock_wraps_at_step_count")
{
    for (const int stepCount : {16, 24, 32, 64})
    {
        INFO("step count " << stepCount);
        // 120 BPM at 48 kHz: 6000 samples per step, so three loops start in three loops of samples.
        beatrix::StepClock clock;
        clock.prepare(48000.0);
        clock.setTempo(120.0);
        clock.setStepCount(stepCount);

        const auto steps = render(clock, std::int64_t{stepCount} * 3 * 6000, 512);

        REQUIRE(steps.size() == static_cast<std::size_t>(stepCount) * 3);
        for (std::size_t i = 0; i < steps.size(); ++i)
        {
            CHECK(steps[i].step == static_cast<int>(i % static_cast<std::size_t>(stepCount)));
        }
        CHECK(steps[static_cast<std::size_t>(stepCount)].sample == std::int64_t{stepCount} * 6000);
    }
}

TEST_CASE("clock_without_a_step_count_wraps_at_16")
{
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);

    const auto steps = render(clock, std::int64_t{17} * 6000, 512);

    REQUIRE(steps.size() == 17);
    CHECK(steps[15].step == 15);
    CHECK(steps[16].step == 0);
}

TEST_CASE("shorter_step_count_wraps_at_the_next_step")
{
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);
    clock.setStepCount(64);
    REQUIRE(render(clock, std::int64_t{41} * 6000, 512).size() == 41); // steps 0 to 40 have started

    clock.setStepCount(16);
    std::array<beatrix::StepEvent, 16> events{};
    REQUIRE(clock.advance(6000 * 2, events) == 2);

    // Step 41 is past the end of the new pattern, so the loop starts again.
    CHECK(events[0].step == 0);
    CHECK(events[1].step == 1);
}

TEST_CASE("longer_step_count_continues_the_pattern")
{
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);
    REQUIRE(render(clock, std::int64_t{10} * 6000, 512).size() == 10); // steps 0 to 9 have started

    clock.setStepCount(24);
    const auto steps = render(clock, std::int64_t{16} * 6000, 512);

    REQUIRE(steps.size() == 16);
    for (std::size_t i = 0; i < steps.size(); ++i)
    {
        CHECK(steps[i].step == static_cast<int>((10 + i) % 24)); // 10 to 23, then 0 to 1
    }
}

TEST_CASE("step_count_survives_reset")
{
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);
    clock.setStepCount(24);
    REQUIRE(render(clock, std::int64_t{30} * 6000, 512).size() == 30);

    clock.reset();

    const auto steps = render(clock, std::int64_t{25} * 6000, 512);
    REQUIRE(steps.size() == 25);
    CHECK(steps[0].step == 0);
    CHECK(steps[23].step == 23);
    CHECK(steps[24].step == 0);
}

TEST_CASE("step_count_that_ends_exactly_at_the_next_step_wraps_there")
{
    beatrix::StepClock clock;
    clock.prepare(48000.0);
    clock.setTempo(120.0);
    clock.setStepCount(24);
    REQUIRE(render(clock, std::int64_t{16} * 6000, 512).size() == 16); // steps 0 to 15 have started

    clock.setStepCount(16);
    std::array<beatrix::StepEvent, 16> events{};
    REQUIRE(clock.advance(6000, events) == 1);

    CHECK(events[0].step == 0); // step 16 does not exist in the new pattern
}
