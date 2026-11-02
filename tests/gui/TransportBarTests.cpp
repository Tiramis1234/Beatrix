#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include "support/FakeTransport.h"

namespace
{
template <typename T>
T& child(juce::Component& parent, const juce::String& id)
{
    auto* component = dynamic_cast<T*>(parent.findChildWithID(id));
    REQUIRE(component != nullptr);
    return *component;
}

void click(juce::Button& button)
{
    REQUIRE(button.onClick != nullptr);
    button.onClick();
}
} // namespace

TEST_CASE("play_button_starts_the_transport")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    auto& play = child<juce::Button>(bar, "play");
    CHECK_FALSE(play.getToggleState());

    click(play);

    CHECK(transport.playCalls == 1);
    CHECK(transport.isPlaying());
    CHECK(play.getToggleState()); // pink while playing
}

TEST_CASE("stop_button_stops_and_counter_shows_step_one")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& play = child<juce::Button>(bar, "play");
    auto& counter = child<juce::Label>(bar, "stepCounter");

    transport.step = 5;
    click(play);
    REQUIRE(counter.getText() == "06 / 16");

    click(child<juce::Button>(bar, "stop"));

    CHECK(transport.stopCalls == 1);
    CHECK_FALSE(transport.isPlaying());
    CHECK_FALSE(play.getToggleState());
    CHECK(counter.getText() == "01 / 16");
}
