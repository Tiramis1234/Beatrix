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
    card.onChange = [&changes](double value) { changes.push_back(value); };

    card.slider().setValue(1000.0, juce::sendNotificationSync);

    CHECK(changes == std::vector<double>{1000.0});
    CHECK(card.valueText() == "1000 Hz");
}

TEST_CASE("card_shows_a_value_from_the_model_without_reporting_it")
{
    beatrix::ParameterCard card = makeCard();
    int changes = 0;
    card.onChange = [&changes](double /*value*/) { ++changes; };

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
