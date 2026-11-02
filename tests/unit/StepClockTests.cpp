#include <beatrix/engine/StepClock.h>

#include <catch2/catch_test_macros.hpp>

#include <array>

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
