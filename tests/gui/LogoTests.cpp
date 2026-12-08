#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/Logo.h>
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
} // namespace

TEST_CASE("logo_image_is_embedded")
{
    const auto logo = beatrix::logoImage();

    REQUIRE(logo.isValid());
    CHECK(logo.getWidth() == 256);
    CHECK(logo.getHeight() == 256);
    // The mark of docs/ui: transparent around the bars, the tallest (third) bar pink and the others cream.
    CHECK(logo.getPixelAt(0, 0).getAlpha() == 0);
    CHECK(logo.getPixelAt(106, 128) == beatrix::colours::accent);
    CHECK(logo.getPixelAt(64, 128) == beatrix::colours::cream);
}

TEST_CASE("transport_bar_reserves_the_logo_area")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);

    auto& logo = child<juce::ImageComponent>(bar, "logo");
    const auto& fileName = child<juce::Label>(bar, "projectFileName");

    CHECK(logo.isVisible());
    CHECK(logo.getImage().getWidth() == beatrix::logoImage().getWidth());
    CHECK(logo.getImagePlacement() == juce::RectanglePlacement(juce::RectanglePlacement::centred));
    // A 30 px mark at the left edge, centred in the bar's height, as in the mockup.
    CHECK(logo.getBounds() == juce::Rectangle<int>(16, 21, 30, 30));
    // The file name follows the mark.
    CHECK(fileName.getX() == logo.getRight() + 16);
    CHECK(child<juce::Button>(bar, "stop").getX() == fileName.getRight() + 16);
}
