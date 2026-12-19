#include <beatrix/model/Pattern.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("steps_default_to_off")
{
    const beatrix::Pattern pattern;

    for (int step = 0; step < beatrix::maxStepsPerPattern; ++step)
    {
        CHECK_FALSE(pattern.isStepOn(step));
    }
}

TEST_CASE("setting_a_step_turns_it_on_and_off")
{
    beatrix::Pattern pattern;

    pattern.setStep(3, true);
    CHECK(pattern.isStepOn(3));
    CHECK_FALSE(pattern.isStepOn(2));

    pattern.setStep(3, false);
    CHECK_FALSE(pattern.isStepOn(3));
}

TEST_CASE("toggling_a_step_switches_it_on_and_off")
{
    beatrix::Pattern pattern;

    pattern.toggleStep(0);
    CHECK(pattern.isStepOn(0));

    pattern.toggleStep(0);
    CHECK_FALSE(pattern.isStepOn(0));
}

TEST_CASE("first_and_last_steps_are_in_range")
{
    beatrix::Pattern pattern;

    pattern.setStep(0, true);
    pattern.toggleStep(beatrix::maxStepsPerPattern - 1);

    CHECK(pattern.isStepOn(0));
    CHECK(pattern.isStepOn(beatrix::maxStepsPerPattern - 1));
}

TEST_CASE("out_of_range_steps_are_ignored")
{
    beatrix::Pattern pattern;
    const beatrix::Pattern untouched;

    for (const int step : {-1, beatrix::maxStepsPerPattern})
    {
        pattern.setStep(step, true);
        pattern.toggleStep(step);
        CHECK_FALSE(pattern.isStepOn(step));
    }

    CHECK(pattern == untouched);
}

TEST_CASE("patterns_with_different_steps_differ")
{
    beatrix::Pattern pattern;
    const beatrix::Pattern copy = pattern;
    CHECK(pattern == copy);

    pattern.setStep(5, true);
    CHECK_FALSE(pattern == copy);
}

TEST_CASE("clear_turns_every_step_off")
{
    beatrix::Pattern pattern;
    for (int step = 0; step < beatrix::maxStepsPerPattern; ++step)
    {
        pattern.setStep(step, true);
    }

    pattern.clear();

    for (int step = 0; step < beatrix::maxStepsPerPattern; ++step)
    {
        CHECK_FALSE(pattern.isStepOn(step));
    }
    CHECK(pattern == beatrix::Pattern{});
}
