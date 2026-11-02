#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>

#include "support/FakeTransport.h"

namespace
{
// MainComponent needs a document and a transport; the layout tests do not use them.
struct MainFixture
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::MainComponent main{document, transport};
};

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

void checkEmbeddedTypeface(beatrix::BeatrixLookAndFeel& lookAndFeel, const juce::Font& font,
                           const juce::String& expected)
{
    const auto typeface = lookAndFeel.getTypefaceForFont(font);

    REQUIRE(typeface != nullptr);
    CHECK(typeface->getName().containsIgnoreCase(expected));
}
} // namespace

TEST_CASE("areas_are_stacked_transport_rack_mixer")
{
    MainFixture fixture;
    auto& main = fixture.main;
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
    MainFixture fixture;
    auto& main = fixture.main;

    for (const auto height : {beatrix::MainComponent::minimumHeight, 900, 1080})
    {
        checkProportions(main, height);
    }
}

TEST_CASE("window_enforces_minimum_size")
{
    MainFixture fixture;
    auto& main = fixture.main;
    // Not added to the desktop: the constrainer clamps the bounds without needing a native window,
    // which also keeps the test headless under xvfb.
    juce::ResizableWindow window("Beatrix", beatrix::colours::graphite, false);
    window.setContentNonOwned(&main, true);
    window.setConstrainer(&main.boundsConstrainer());

    window.setBoundsConstrained(juce::Rectangle<int>(0, 0, 400, 300));

    CHECK(beatrix::MainComponent::minimumWidth == 1024);
    CHECK(beatrix::MainComponent::minimumHeight == 640);
    CHECK(window.getWidth() == 1024);
    CHECK(window.getHeight() == 640);
}

TEST_CASE("default_font_uses_embedded_ui_typeface")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    checkEmbeddedTypeface(lookAndFeel, juce::Font(juce::FontOptions(14.0F)), beatrix::BeatrixLookAndFeel::uiFontName);
}

TEST_CASE("default_monospaced_font_uses_embedded_mono_typeface")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;
    const auto namedMonoFont = juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 14.0F, juce::Font::plain);

    checkEmbeddedTypeface(lookAndFeel, juce::Font(namedMonoFont), beatrix::BeatrixLookAndFeel::monoFontName);
}

TEST_CASE("look_and_feel_uses_mockup_colours")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    CHECK(lookAndFeel.findColour(juce::ResizableWindow::backgroundColourId) == beatrix::colours::graphite);
    CHECK(lookAndFeel.findColour(juce::TextButton::buttonColourId) == beatrix::colours::panel);
    CHECK(lookAndFeel.findColour(juce::TextButton::buttonOnColourId) == beatrix::colours::accent);
    CHECK(lookAndFeel.findColour(juce::TextButton::textColourOffId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::TextEditor::outlineColourId) == beatrix::colours::line);

    checkEmbeddedTypeface(
        lookAndFeel, juce::Font(juce::FontOptions(beatrix::BeatrixLookAndFeel::uiFontName, 14.0F, juce::Font::plain)),
        beatrix::BeatrixLookAndFeel::uiFontName);
    checkEmbeddedTypeface(
        lookAndFeel, juce::Font(juce::FontOptions(beatrix::BeatrixLookAndFeel::monoFontName, 14.0F, juce::Font::plain)),
        beatrix::BeatrixLookAndFeel::monoFontName);
}
