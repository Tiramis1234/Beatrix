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
