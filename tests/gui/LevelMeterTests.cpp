#include <beatrix/engine/PeakMeter.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/LevelMeter.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

namespace
{
using beatrix::LevelMeter;
using beatrix::StereoPeak;

constexpr float oneDbStep = 1.0F / 60.0F; // the meter falls 1 dB per poll over a 60 dB range

juce::Button& clipLampOf(LevelMeter& meter)
{
    auto* lamp = dynamic_cast<juce::Button*>(meter.findChildWithID("clip"));
    REQUIRE(lamp != nullptr);
    return *lamp;
}

// A meter that is 40 wide and 100 high (vertical) or 100 wide and 40 high (horizontal).
struct MeterFixture
{
    explicit MeterFixture(LevelMeter::Orientation orientation, bool withClipLamp = false)
        : meter(orientation, beatrix::colours::cream)
    {
        meter.showClipIndicator(withClipLamp);
        if (orientation == LevelMeter::Orientation::vertical)
        {
            meter.setSize(40, 100);
        }
        else
        {
            meter.setSize(100, 40);
        }
    }

    LevelMeter meter;
};
juce::Colour pixelAt(LevelMeter& meter, juce::Point<int> point)
{
    return meter.createComponentSnapshot(meter.getLocalBounds(), false, 1.0F).getPixelAt(point.x, point.y);
}
} // namespace

TEST_CASE("meter_shows_each_channel_on_a_decibel_scale")
{
    LevelMeter meter(LevelMeter::Orientation::vertical, beatrix::colours::cream);

    meter.setPeak({.left = 1.0F, .right = 0.1F}); // 0 dBFS and -20 dBFS

    CHECK(meter.level(0) == Catch::Approx(1.0F));
    CHECK(meter.level(1) == Catch::Approx(40.0F / 60.0F).margin(1e-4));
}

TEST_CASE("meter_stops_at_the_floor_and_the_top_of_the_scale")
{
    LevelMeter meter(LevelMeter::Orientation::vertical, beatrix::colours::cream);

    meter.setPeak({.left = 4.0F, .right = 0.0005F}); // +12 dBFS, below the -60 dB floor

    CHECK(meter.level(0) == 1.0F);
    CHECK(meter.level(1) == 0.0F);
}

TEST_CASE("meter_decays_between_polls")
{
    LevelMeter meter(LevelMeter::Orientation::vertical, beatrix::colours::cream);
    meter.setPeak({.left = 1.0F, .right = 1.0F});

    meter.setPeak({});
    CHECK(meter.level(0) == Catch::Approx(1.0F - oneDbStep).margin(1e-5));
    CHECK(meter.level(1) == Catch::Approx(1.0F - oneDbStep).margin(1e-5));

    meter.setPeak({});
    CHECK(meter.level(0) == Catch::Approx(1.0F - 2.0F * oneDbStep).margin(1e-5));
}

TEST_CASE("meter_decay_stops_at_silence")
{
    LevelMeter meter(LevelMeter::Orientation::vertical, beatrix::colours::cream);
    meter.setPeak({.left = 0.5F, .right = 0.0F});

    for (int poll = 0; poll < 100; ++poll)
    {
        meter.setPeak({});
    }

    CHECK(meter.level(0) == 0.0F);
}

TEST_CASE("a_louder_peak_raises_the_meter_at_once_and_a_quieter_one_does_not_lower_it")
{
    LevelMeter meter(LevelMeter::Orientation::vertical, beatrix::colours::cream);
    meter.setPeak({.left = 0.1F, .right = 1.0F});

    meter.setPeak({.left = 1.0F, .right = 0.5F}); // 0.5 is -6 dB, below the falling right bar

    CHECK(meter.level(0) == Catch::Approx(1.0F));
    CHECK(meter.level(1) == Catch::Approx(1.0F - oneDbStep).margin(1e-5));
}

TEST_CASE("vertical_meter_fills_each_bar_from_the_bottom")
{
    MeterFixture fixture(LevelMeter::Orientation::vertical);
    auto& meter = fixture.meter;
    meter.setPeak({.left = 1.0F, .right = 0.0F});

    const auto left = meter.barBounds(0);
    const auto right = meter.barBounds(1);

    CHECK(pixelAt(meter, left.getCentre()) == beatrix::colours::cream);
    CHECK(pixelAt(meter, {left.getCentreX(), left.getBottom() - 1}) == beatrix::colours::cream);
    CHECK(pixelAt(meter, right.getCentre()) == beatrix::colours::graphite);
    CHECK(left.getRight() < right.getX());
}

TEST_CASE("vertical_meter_fills_half_the_bar_at_minus_thirty_decibels")
{
    MeterFixture fixture(LevelMeter::Orientation::vertical);
    auto& meter = fixture.meter;
    meter.setPeak({.left = juce::Decibels::decibelsToGain(-30.0F), .right = 0.0F});

    const auto bar = meter.barBounds(0);

    CHECK(pixelAt(meter, {bar.getCentreX(), bar.getY() + (bar.getHeight() / 4)}) == beatrix::colours::graphite);
    CHECK(pixelAt(meter, {bar.getCentreX(), bar.getBottom() - (bar.getHeight() / 4)}) == beatrix::colours::cream);
}

TEST_CASE("horizontal_meter_stacks_the_bars_and_fills_them_from_the_left")
{
    MeterFixture fixture(LevelMeter::Orientation::horizontal);
    auto& meter = fixture.meter;
    meter.setPeak({.left = 0.0F, .right = 1.0F});

    const auto left = meter.barBounds(0);
    const auto right = meter.barBounds(1);

    CHECK(left.getBottom() < right.getY()); // left above right
    CHECK(pixelAt(meter, left.getCentre()) == beatrix::colours::graphite);
    CHECK(pixelAt(meter, {right.getX() + 1, right.getCentreY()}) == beatrix::colours::cream);
    CHECK(pixelAt(meter, {right.getRight() - 1, right.getCentreY()}) == beatrix::colours::cream);
}

TEST_CASE("meter_uses_the_colour_it_is_given")
{
    LevelMeter meter(LevelMeter::Orientation::vertical, beatrix::colours::accent);
    meter.setSize(40, 100);
    meter.setPeak({.left = 1.0F, .right = 1.0F});

    CHECK(pixelAt(meter, meter.barBounds(1).getCentre()) == beatrix::colours::accent);
}

TEST_CASE("clip_indicator_is_hidden_until_it_is_asked_for")
{
    MeterFixture fixture(LevelMeter::Orientation::vertical);
    auto& meter = fixture.meter;
    CHECK_FALSE(clipLampOf(meter).isVisible());

    meter.showClipIndicator(true);
    CHECK(clipLampOf(meter).isVisible());
    CHECK(meter.getLocalBounds().contains(clipLampOf(meter).getBounds()));

    meter.showClipIndicator(false);
    CHECK_FALSE(clipLampOf(meter).isVisible());
}

TEST_CASE("clip_indicator_does_not_cover_the_bars")
{
    for (const auto orientation : {LevelMeter::Orientation::vertical, LevelMeter::Orientation::horizontal})
    {
        MeterFixture fixture(orientation, true);
        auto& meter = fixture.meter;
        const auto lamp = clipLampOf(meter).getBounds();

        CHECK_FALSE(lamp.intersects(meter.barBounds(0)));
        CHECK_FALSE(lamp.intersects(meter.barBounds(1)));
    }
}

TEST_CASE("clip_indicator_shows_the_clip_state")
{
    MeterFixture fixture(LevelMeter::Orientation::vertical, true);
    auto& meter = fixture.meter;
    auto& lamp = clipLampOf(meter);
    const auto centre = lamp.getBounds().getCentre();
    CHECK_FALSE(meter.clipped());
    const auto off = pixelAt(meter, centre);

    meter.setClipped(true);

    CHECK(meter.clipped());
    CHECK(lamp.getToggleState());
    CHECK(pixelAt(meter, centre) == beatrix::colours::accent);
    CHECK(off == beatrix::colours::line);

    meter.setClipped(false);
    CHECK_FALSE(lamp.getToggleState());
}

TEST_CASE("clicking_the_clip_indicator_resets_it")
{
    MeterFixture fixture(LevelMeter::Orientation::vertical, true);
    auto& meter = fixture.meter;
    int resets = 0;
    meter.setClipResetHandler([&resets] { ++resets; });
    meter.setClipped(true);
    auto& lamp = clipLampOf(meter);
    REQUIRE(lamp.onClick != nullptr);

    lamp.onClick();

    CHECK_FALSE(meter.clipped());
    CHECK_FALSE(lamp.getToggleState());
    CHECK(resets == 1);
}

TEST_CASE("clicking_the_clip_indicator_without_a_handler_only_clears_it")
{
    MeterFixture fixture(LevelMeter::Orientation::vertical, true);
    auto& meter = fixture.meter;
    meter.setClipped(true);

    clipLampOf(meter).onClick();

    CHECK_FALSE(meter.clipped());
}
