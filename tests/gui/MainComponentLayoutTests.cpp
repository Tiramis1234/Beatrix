#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>

namespace
{
struct MainFixture
{
    beatrix::MainComponent main;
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

juce::Font namedFont(const juce::String& name, int style = juce::Font::plain)
{
    return {juce::FontOptions(name, 14.0F, style)};
}

void checkEmbeddedStyle(beatrix::BeatrixLookAndFeel& lookAndFeel, const juce::Font& font,
                        const juce::String& expectedName, const juce::String& expectedStyle)
{
    checkEmbeddedTypeface(lookAndFeel, font, expectedName);
    CHECK(lookAndFeel.getTypefaceForFont(font)->getStyle() == expectedStyle);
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

TEST_CASE("look_and_feel_sets_remaining_mockup_colours")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    CHECK(lookAndFeel.findColour(juce::DocumentWindow::textColourId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::TextButton::textColourOnId) == beatrix::colours::graphite);
    CHECK(lookAndFeel.findColour(juce::TextEditor::backgroundColourId) == beatrix::colours::panel);
    CHECK(lookAndFeel.findColour(juce::TextEditor::textColourId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::TextEditor::highlightColourId) == beatrix::colours::accent);
    CHECK(lookAndFeel.findColour(juce::ComboBox::backgroundColourId) == beatrix::colours::panel);
    CHECK(lookAndFeel.findColour(juce::ComboBox::textColourId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::ComboBox::outlineColourId) == beatrix::colours::line);
    CHECK(lookAndFeel.findColour(juce::PopupMenu::backgroundColourId) == beatrix::colours::panel);
    CHECK(lookAndFeel.findColour(juce::PopupMenu::textColourId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::PopupMenu::highlightedBackgroundColourId) == beatrix::colours::accent);
    CHECK(lookAndFeel.findColour(juce::Slider::thumbColourId) == beatrix::colours::cream);
    CHECK(lookAndFeel.findColour(juce::Slider::trackColourId) == beatrix::colours::line);
}

TEST_CASE("bold_fonts_use_embedded_bold_faces")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    checkEmbeddedStyle(lookAndFeel, namedFont(beatrix::BeatrixLookAndFeel::uiFontName, juce::Font::bold),
                       beatrix::BeatrixLookAndFeel::uiFontName, "Bold");
    checkEmbeddedStyle(lookAndFeel, namedFont(beatrix::BeatrixLookAndFeel::monoFontName, juce::Font::bold),
                       beatrix::BeatrixLookAndFeel::monoFontName, "Bold");
}

TEST_CASE("plain_fonts_use_embedded_regular_faces")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    checkEmbeddedStyle(lookAndFeel, namedFont(beatrix::BeatrixLookAndFeel::uiFontName),
                       beatrix::BeatrixLookAndFeel::uiFontName, "Regular");
    checkEmbeddedStyle(lookAndFeel, namedFont(beatrix::BeatrixLookAndFeel::monoFontName),
                       beatrix::BeatrixLookAndFeel::monoFontName, "Regular");
}

TEST_CASE("unknown_font_does_not_use_embedded_faces")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    // Whatever the system falls back to, it must not be one of the objects the look and feel owns.
    const auto typeface = lookAndFeel.getTypefaceForFont(namedFont("Beatrix Test Font That Is Not Installed"));

    for (const auto* name : {beatrix::BeatrixLookAndFeel::uiFontName, beatrix::BeatrixLookAndFeel::monoFontName})
    {
        CHECK(typeface.get() != lookAndFeel.getTypefaceForFont(namedFont(name)).get());
    }
}

TEST_CASE("default_and_named_fonts_share_the_embedded_face")
{
    beatrix::BeatrixLookAndFeel lookAndFeel;

    // JUCE can also find the embedded faces by name, so only the identity shows that no lookup took place.
    const auto ui = lookAndFeel.getTypefaceForFont(namedFont(beatrix::BeatrixLookAndFeel::uiFontName));
    const auto mono = lookAndFeel.getTypefaceForFont(namedFont(beatrix::BeatrixLookAndFeel::monoFontName));

    CHECK(lookAndFeel.getTypefaceForFont(namedFont(juce::Font::getDefaultSansSerifFontName())).get() == ui.get());
    CHECK(lookAndFeel.getTypefaceForFont(namedFont(juce::Font::getDefaultMonospacedFontName())).get() == mono.get());
}

TEST_CASE("main_component_shows_tooltips")
{
    MainFixture fixture;
    int tooltipWindows = 0;
    for (auto* child : fixture.main.getChildren())
    {
        tooltipWindows += dynamic_cast<juce::TooltipWindow*>(child) != nullptr ? 1 : 0;
    }

    CHECK(tooltipWindows == 1);
}
