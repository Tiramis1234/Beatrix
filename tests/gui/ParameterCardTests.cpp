#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ParameterCard.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace
{
// A card for 0..10 that writes values as "N u", at the size of the synth editor's envelope cards.
struct CardFixture
{
    CardFixture()
    {
        card.slider().setRange(0.0, 10.0);
        card.slider().textFromValueFunction = [](double value) { return juce::String(value, 1) + " u"; };
        card.setSize(205, beatrix::ParameterCard::preferredHeight);
    }

    beatrix::ParameterCard card{"level", "Level", "0 u", "10 u"};
};

// The labels in the order the card adds them: title, value, then the range ends; the slider sits between them.
juce::Label& labelAt(beatrix::ParameterCard& card, int index)
{
    auto* label = dynamic_cast<juce::Label*>(card.getChildComponent(index));
    REQUIRE(label != nullptr);
    return *label;
}

void checkLabel(juce::Label& label, const char* typeface, float height, bool bold, juce::Colour colour,
                juce::Justification justification)
{
    CHECK(label.getFont().getTypefaceName() == typeface);
    CHECK(label.getFont().getHeight() == height);
    CHECK(label.getFont().isBold() == bold);
    CHECK(label.findColour(juce::Label::textColourId) == colour);
    CHECK(label.getJustificationType() == justification);
}

void recordChanges(beatrix::ParameterCard& card, std::vector<double>& changes)
{
    card.setOnChange([&changes](double value) { changes.push_back(value); });
}
} // namespace

TEST_CASE("card_has_ids_for_itself_its_slider_and_its_value")
{
    CardFixture fixture;

    CHECK(fixture.card.getComponentID() == "levelCard");
    CHECK(fixture.card.slider().getComponentID() == "level");
    CHECK(labelAt(fixture.card, 1).getComponentID() == "levelValue");
}

TEST_CASE("card_shows_its_title_and_range")
{
    CardFixture fixture;
    auto& card = fixture.card;

    CHECK(labelAt(card, 0).getText() == "Level");
    CHECK(labelAt(card, 3).getText() == "0 u");
    CHECK(labelAt(card, 4).getText() == "10 u");
}

TEST_CASE("card_labels_use_the_mockup_fonts")
{
    CardFixture fixture;
    auto& card = fixture.card;
    using beatrix::BeatrixLookAndFeel;

    checkLabel(labelAt(card, 0), BeatrixLookAndFeel::uiFontName, 14.0F, false, beatrix::colours::cream,
               juce::Justification::centredLeft);
    checkLabel(labelAt(card, 1), BeatrixLookAndFeel::monoFontName, 14.0F, true, beatrix::colours::cream,
               juce::Justification::centredRight);
    checkLabel(labelAt(card, 3), BeatrixLookAndFeel::monoFontName, 10.0F, false, beatrix::colours::muted,
               juce::Justification::centredLeft);
    checkLabel(labelAt(card, 4), BeatrixLookAndFeel::monoFontName, 10.0F, false, beatrix::colours::muted,
               juce::Justification::centredRight);
}

TEST_CASE("card_slider_is_a_plain_horizontal_slider")
{
    CardFixture fixture;
    auto& slider = fixture.card.slider();

    CHECK(slider.getSliderStyle() == juce::Slider::LinearHorizontal);
    CHECK(slider.getTextBoxPosition() == juce::Slider::NoTextBox);
    CHECK(slider.findColour(juce::Slider::backgroundColourId) == beatrix::colours::graphite);
}

TEST_CASE("card_lays_out_its_rows_inside_the_padding")
{
    CardFixture fixture;
    auto& card = fixture.card;

    // 16 px padding; the top and the bottom row are split in two halves.
    CHECK(labelAt(card, 0).getBounds() == juce::Rectangle<int>(16, 16, 86, 20));
    CHECK(labelAt(card, 1).getBounds() == juce::Rectangle<int>(102, 16, 87, 20));
    CHECK(card.slider().getBounds() == juce::Rectangle<int>(16, 36, 173, 24));
    CHECK(labelAt(card, 3).getBounds() == juce::Rectangle<int>(16, 60, 86, 16));
    CHECK(labelAt(card, 4).getBounds() == juce::Rectangle<int>(102, 60, 87, 16));
}

TEST_CASE("set_value_shows_the_value_without_reporting_it")
{
    CardFixture fixture;
    std::vector<double> changes;
    recordChanges(fixture.card, changes);

    fixture.card.setValue(2.5);

    CHECK(fixture.card.slider().getValue() == 2.5);
    CHECK(labelAt(fixture.card, 1).getText() == "2.5 u");
    CHECK(changes.empty());
}

TEST_CASE("moving_the_slider_reports_the_value")
{
    CardFixture fixture;
    std::vector<double> changes;
    recordChanges(fixture.card, changes);

    fixture.card.slider().setValue(7.0, juce::sendNotificationSync);

    CHECK(changes == std::vector<double>{7.0});
}

TEST_CASE("card_without_a_handler_ignores_slider_moves")
{
    CardFixture fixture;

    fixture.card.slider().setValue(7.0, juce::sendNotificationSync);

    CHECK(fixture.card.slider().getValue() == 7.0);
}

TEST_CASE("card_is_a_panel")
{
    CardFixture fixture;
    auto& card = fixture.card;

    const auto image = card.createComponentSnapshot(card.getLocalBounds(), false, 1.0F);

    CHECK(image.getPixelAt(card.getWidth() / 2, 8) == beatrix::colours::panel);
    CHECK(image.getPixelAt(card.getWidth() / 2, 0) == beatrix::colours::line);
}
