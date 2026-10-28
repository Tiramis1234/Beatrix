#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>

namespace
{
std::array<juce::Component*, 3> areasOf(beatrix::MainComponent& main)
{
    return {&main.transportBar(), &main.channelRack(), &main.mixerView()};
}

// The mockup's 450 px channel rack and 380 px mixer share the space below the transport bar.
constexpr double channelRackShare = 450.0 / 830.0;

void checkAreaFillsWidth(juce::Component& area, const juce::Component& main)
{
    CHECK(area.isVisible());
    CHECK(area.getX() == 0);
    CHECK(area.getWidth() == main.getWidth());
}

void checkProportions(beatrix::MainComponent& main, int height)
{
    main.setSize(beatrix::MainComponent::minimumWidth, height);

    const auto transport = main.transportBar().getHeight();
    const auto rack = main.channelRack().getHeight();
    const auto available = height - transport;
    const auto expected = static_cast<double>(available) * channelRackShare;

    INFO("window height " << height);
    CHECK(transport == beatrix::MainComponent::transportBarHeight);
    CHECK(rack + main.mixerView().getHeight() == available);
    CHECK(static_cast<double>(rack) == Catch::Approx(expected).margin(1.0));
}

void checkMockupPalette()
{
    CHECK(beatrix::colours::graphite == juce::Colour(0xff1c1b1a));
    CHECK(beatrix::colours::panel == juce::Colour(0xff242321));
    CHECK(beatrix::colours::line == juce::Colour(0xff3a3734));
    CHECK(beatrix::colours::cream == juce::Colour(0xffece8e3));
    CHECK(beatrix::colours::muted == juce::Colour(0xff9a948c));
    CHECK(beatrix::colours::accent == juce::Colour(0xffe8457c));
}

void checkEmbeddedTypeface(beatrix::BeatrixLookAndFeel& lookAndFeel, const juce::String& name)
{
    const auto typeface = lookAndFeel.getTypefaceForFont(juce::Font(juce::FontOptions(name, 14.0F, juce::Font::plain)));

    REQUIRE(typeface != nullptr);
    CHECK(typeface->getName().containsIgnoreCase(name));
}
} // namespace

TEST_CASE("areas_are_stacked_transport_rack_mixer")
{
    beatrix::MainComponent main;
    main.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::minimumHeight);

    const auto transport = main.transportBar().getBounds();
    const auto rack = main.channelRack().getBounds();
    const auto mixer = main.mixerView().getBounds();

    CHECK(transport.getY() == 0);
    CHECK(rack.getY() == transport.getBottom());
    CHECK(mixer.getY() == rack.getBottom());
    CHECK(mixer.getBottom() == main.getHeight());

    for (auto* area : areasOf(main))
    {
        checkAreaFillsWidth(*area, main);
    }
}

TEST_CASE("areas_keep_proportions_when_resized")
{
    beatrix::MainComponent main;

    for (const auto height : {beatrix::MainComponent::minimumHeight, 900, 1080})
    {
        checkProportions(main, height);
    }
}

TEST_CASE("window_enforces_minimum_size")
{
    beatrix::MainComponent main;
    // Not added to the desktop: the constrainer clamps the bounds without needing a native window,
    // which also keeps the test headless under xvfb.
    juce::ResizableWindow window("Beatrix", beatrix::colours::graphite, false);
    window.setContentNonOwned(&main, true);
    window.setConstrainer(&main.boundsConstrainer());

    window.setBoundsConstrained(juce::Rectangle<int>(0, 0, 400, 300));

    CHECK(window.getWidth() == beatrix::MainComponent::minimumWidth);
    CHECK(window.getHeight() == beatrix::MainComponent::minimumHeight);
}

TEST_CASE("look_and_feel_uses_mockup_colours")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    checkMockupPalette();
    CHECK(lookAndFeel.findColour(juce::ResizableWindow::backgroundColourId) == beatrix::colours::graphite);
    CHECK(lookAndFeel.findColour(juce::TextButton::buttonColourId) == beatrix::colours::panel);
    CHECK(lookAndFeel.findColour(juce::TextButton::textColourOffId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::Label::textColourId) == beatrix::colours::cream);

    checkEmbeddedTypeface(lookAndFeel, beatrix::BeatrixLookAndFeel::uiFontName);
    checkEmbeddedTypeface(lookAndFeel, beatrix::BeatrixLookAndFeel::monoFontName);
}
