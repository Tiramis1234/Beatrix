#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ParameterCard.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace
{
juce::String hertz(double value)
{
    return juce::String(juce::roundToInt(value)) + " Hz";
}

beatrix::ParameterCard makeCard()
{
    return {"Cutoff", {20.0, 20000.0}, hertz, "20 Hz", "20 kHz"};
}

juce::Label* labelWithId(juce::Component& parent, const juce::String& id)
{
    return dynamic_cast<juce::Label*>(parent.findChildWithID(id));
}
} // namespace

TEST_CASE("card_shows_its_name_value_and_range")
{
    beatrix::ParameterCard card = makeCard();

    card.setValue(440.0);

    REQUIRE(labelWithId(card, "name") != nullptr);
    CHECK(labelWithId(card, "name")->getText() == "Cutoff");
    CHECK(card.valueText() == "440 Hz");
    CHECK(labelWithId(card, "minimum")->getText() == "20 Hz");
    CHECK(labelWithId(card, "maximum")->getText() == "20 kHz");
    CHECK(card.slider().getMinimum() == 20.0);
    CHECK(card.slider().getMaximum() == 20000.0);
}

TEST_CASE("card_reports_a_value_the_user_sets")
{
    beatrix::ParameterCard card = makeCard();
    std::vector<double> changes;
    card.setChangeHandler([&changes](double value) { changes.push_back(value); });

    card.slider().setValue(1000.0, juce::sendNotificationSync);

    CHECK(changes == std::vector<double>{1000.0});
    CHECK(card.valueText() == "1000 Hz");
}

TEST_CASE("card_shows_a_value_from_the_model_without_reporting_it")
{
    beatrix::ParameterCard card = makeCard();
    int changes = 0;
    card.setChangeHandler([&changes](double /*value*/) { ++changes; });

    card.setValue(1000.0);

    CHECK(changes == 0);
    CHECK(card.slider().getValue() == 1000.0);
}

TEST_CASE("card_without_a_handler_ignores_changes")
{
    beatrix::ParameterCard card = makeCard();

    card.slider().setValue(1000.0, juce::sendNotificationSync);

    CHECK(card.valueText() == "1000 Hz");
}

TEST_CASE("card_lays_out_the_slider_below_the_name")
{
    beatrix::ParameterCard card = makeCard();

    card.setSize(220, 96);
    const auto image = card.createComponentSnapshot(card.getLocalBounds());

    CHECK(card.slider().getY() >= labelWithId(card, "name")->getBottom());
    CHECK(labelWithId(card, "minimum")->getY() > card.slider().getY());
    CHECK(card.slider().getRight() <= card.getWidth());
    CHECK(image.getWidth() == 220);
}

TEST_CASE("card_labels_use_the_mockup_fonts_and_colours")
{
    beatrix::ParameterCard card = makeCard();
    auto& name = *labelWithId(card, "name");
    auto& value = *labelWithId(card, "value");
    auto& minimum = *labelWithId(card, "minimum");
    auto& maximum = *labelWithId(card, "maximum");

    CHECK(name.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::uiFontName);
    CHECK(value.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(minimum.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(name.getFont().getHeight() == 15.0F);
    CHECK(minimum.getFont().getHeight() == 10.0F);
    CHECK(maximum.getFont().getHeight() == 10.0F);
    CHECK(name.findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(value.findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(minimum.findColour(juce::Label::textColourId) == beatrix::colours::muted);
    CHECK(maximum.findColour(juce::Label::textColourId) == beatrix::colours::muted);
    CHECK(name.getJustificationType() == juce::Justification::centredLeft);
    CHECK(value.getJustificationType() == juce::Justification::centredRight);
    CHECK(minimum.getJustificationType() == juce::Justification::centredLeft);
    CHECK(maximum.getJustificationType() == juce::Justification::centredRight);
    CHECK(name.getBorderSize() == juce::BorderSize<int>());
    CHECK(maximum.getBorderSize() == juce::BorderSize<int>());
    CHECK(card.slider().findColour(juce::Slider::trackColourId) == beatrix::colours::muted);
    CHECK(card.slider().findColour(juce::Slider::backgroundColourId) == beatrix::colours::graphite);
    CHECK(card.slider().findColour(juce::Slider::thumbColourId) == beatrix::colours::cream);
}

TEST_CASE("card_places_every_part_at_its_mockup_position")
{
    beatrix::ParameterCard card = makeCard();

    card.setSize(220, 96);

    // 16 px padding at the sides and 8 px at the top and bottom; the name and value share the title row.
    CHECK(labelWithId(card, "name")->getBounds() == juce::Rectangle<int>(16, 8, 94, 24));
    CHECK(labelWithId(card, "value")->getBounds() == juce::Rectangle<int>(110, 8, 94, 24));
    CHECK(card.slider().getBounds() == juce::Rectangle<int>(16, 32, 188, 24));
    CHECK(labelWithId(card, "minimum")->getBounds() == juce::Rectangle<int>(16, 56, 94, 16));
    CHECK(labelWithId(card, "maximum")->getBounds() == juce::Rectangle<int>(110, 56, 94, 16));
}

TEST_CASE("card_paints_a_panel_with_an_outline")
{
    beatrix::ParameterCard card = makeCard();
    card.setSize(220, 96);

    const auto image = card.createComponentSnapshot(card.getLocalBounds());

    CHECK(image.getPixelAt(8, 48) == beatrix::colours::panel);
    CHECK(image.getPixelAt(110, 0) == beatrix::colours::line);
    CHECK(image.getPixelAt(0, 48) == beatrix::colours::line);
}
