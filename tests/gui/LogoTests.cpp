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
    // The mark of the mockup: a transparent background, the tallest bar pink and the others cream.
    CHECK(logo.getPixelAt(0, 0).getAlpha() == 0);
    CHECK(logo.getPixelAt(106, 128) == beatrix::colours::accent);
    CHECK(logo.getPixelAt(64, 128) == beatrix::colours::cream);
}

TEST_CASE("transport_bar_reserves_the_logo_area")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1600, 72);
    auto& logo = child<juce::ImageComponent>(bar, "logo");
    auto& wordmark = child<juce::Label>(bar, "wordmark");
    auto& fileName = child<juce::Label>(bar, "projectFileName");

    // A wide bar shows the whole logo of the mockup: the mark at the left edge, "beatrix" and a line before the name.
    CHECK(logo.getBounds() == juce::Rectangle<int>(16, 21, 30, 30));
    CHECK(logo.getImage().getWidth() == beatrix::logoImage().getWidth());
    CHECK(logo.isVisible());
    CHECK(wordmark.isVisible());
    CHECK(wordmark.getText() == "beatrix");
    CHECK(wordmark.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::uiFontName);
    CHECK(wordmark.getFont().isBold());
    CHECK(wordmark.getFont().getHeight() == 21.0F);
    CHECK(wordmark.findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(wordmark.getX() == logo.getRight() + 10);
    CHECK(wordmark.getWidth() == 76);
    CHECK(fileName.getX() == wordmark.getRight() + 33);
    CHECK(fileName.getWidth() == 160);

    const auto snapshot = bar.createComponentSnapshot(bar.getLocalBounds(), true, 1.0F);
    CHECK(snapshot.getPixelAt(wordmark.getRight() + 16, 36) == beatrix::colours::line);
    CHECK(snapshot.getPixelAt(wordmark.getRight() + 16, 21) != beatrix::colours::line); // the line is 28 px tall
    CHECK(snapshot.getPixelAt(wordmark.getRight() + 15, 36) != beatrix::colours::line);

    // The narrowest window keeps the mark and the file name and drops "beatrix" with its line.
    bar.setSize(1024, 72);
    CHECK(logo.getBounds() == juce::Rectangle<int>(16, 21, 30, 30));
    CHECK_FALSE(wordmark.isVisible());
    CHECK(fileName.getX() == logo.getRight() + 16);
    CHECK(fileName.getWidth() > 0);
    const auto narrow = bar.createComponentSnapshot(bar.getLocalBounds(), true, 1.0F);
    for (int x = logo.getRight(); x < fileName.getX(); ++x)
    {
        CHECK(narrow.getPixelAt(x, 36) != beatrix::colours::line);
    }

    // "beatrix" comes back only once the file name has its full width.
    bar.setSize(1242, 72);
    CHECK_FALSE(wordmark.isVisible());
    bar.setSize(1243, 72);
    CHECK(wordmark.isVisible());
    CHECK(fileName.getWidth() == 160);
}
