#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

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

TEST_CASE("export_wav_button_calls_its_handler")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);
    int calls = 0;
    bar.setExportHandler([&calls] { ++calls; });

    auto& button = child<juce::Button>(bar, "exportWav");
    CHECK(button.getButtonText() == "Export WAV");
    CHECK(button.isVisible());
    CHECK(button.getRight() == 1024 - 16); // right edge, inside the bar's padding, as in the mockup
    CHECK(child<juce::Button>(bar, "audioSettings").getRight() < button.getX());
    // Cream with dark text, unlike the other buttons.
    CHECK(button.findColour(juce::TextButton::buttonColourId) == beatrix::colours::cream);
    CHECK(button.findColour(juce::TextButton::textColourOffId) == beatrix::colours::graphite);

    click(button);

    CHECK(calls == 1);
}

TEST_CASE("export_wav_button_without_a_handler_does_nothing")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    click(child<juce::Button>(bar, "exportWav"));

    CHECK_FALSE(transport.isPlaying());
}
