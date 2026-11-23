#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorStyle.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

namespace
{
const beatrix::LabelStyle boldCream{.typeface = beatrix::BeatrixLookAndFeel::uiFontName,
                                    .height = 18.0F,
                                    .bold = true,
                                    .colour = beatrix::colours::cream,
                                    .justification = juce::Justification::centredLeft};
const beatrix::LabelStyle plainMuted{.typeface = beatrix::BeatrixLookAndFeel::monoFontName,
                                     .height = 11.0F,
                                     .bold = false,
                                     .colour = beatrix::colours::muted,
                                     .justification = juce::Justification::centredRight};

// The panel painted on a transparent 40 x 24 image.
juce::Image paintedPanel(juce::Colour fill)
{
    juce::Image image(juce::Image::ARGB, 40, 24, true);
    juce::Graphics g(image);
    beatrix::paintPanel(g, image.getBounds().toFloat(), fill);
    return image;
}
} // namespace

TEST_CASE("label_style_sets_font_colour_and_alignment")
{
    juce::Label label;

    beatrix::applyLabelStyle(label, boldCream);

    CHECK(label.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::uiFontName);
    CHECK(label.getFont().getHeight() == 18.0F);
    CHECK(label.getFont().isBold());
    CHECK(label.findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(label.getJustificationType() == juce::Justification::centredLeft);
    CHECK(label.getBorderSize() == juce::BorderSize<int>());
}

TEST_CASE("plain_label_style_is_not_bold")
{
    juce::Label label;

    beatrix::applyLabelStyle(label, plainMuted);

    CHECK(label.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(label.getFont().getHeight() == 11.0F);
    CHECK_FALSE(label.getFont().isBold());
    CHECK(label.findColour(juce::Label::textColourId) == beatrix::colours::muted);
    CHECK(label.getJustificationType() == juce::Justification::centredRight);
}

TEST_CASE("component_ids_are_given_to_each_component")
{
    juce::Label first;
    juce::TextButton second;

    beatrix::setComponentIds({{&first, "first"}, {&second, "second"}});

    CHECK(first.getComponentID() == "first");
    CHECK(second.getComponentID() == "second");
}

TEST_CASE("panel_is_filled_and_outlined_with_rounded_corners")
{
    const auto image = paintedPanel(beatrix::colours::panel);

    CHECK(image.getPixelAt(20, 12) == beatrix::colours::panel);
    CHECK(image.getPixelAt(20, 0) == beatrix::colours::line);
    CHECK(image.getPixelAt(20, 23) == beatrix::colours::line);
    CHECK(image.getPixelAt(0, 12) == beatrix::colours::line);
    CHECK(image.getPixelAt(0, 0).getAlpha() == 0); // the corner is rounded off
}

TEST_CASE("panel_uses_the_given_fill")
{
    const auto image = paintedPanel(beatrix::colours::graphite);

    CHECK(image.getPixelAt(20, 12) == beatrix::colours::graphite);
}
