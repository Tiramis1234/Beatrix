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

// Whether any pixel of the row between the two x positions has the separator line's colour.
bool drawsLineBetween(const juce::Image& image, int from, int to, int y)
{
    for (int x = from; x < to; ++x)
    {
        if (image.getPixelAt(x, y) == beatrix::colours::line)
        {
            return true;
        }
    }
    return false;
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

// Each test case below builds its own bar, so clang-tidy's cognitive complexity limit holds for each.
TEST_CASE("transport_bar_reserves_the_logo_area")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);
    auto& logo = child<juce::ImageComponent>(bar, "logo");
    auto& wordmark = child<juce::Label>(bar, "wordmark");
    auto& fileName = child<juce::Label>(bar, "projectFileName");

    // The narrowest window keeps the mark at the left edge and the file name, and drops "beatrix" with its line.
    CHECK(logo.getBounds() == juce::Rectangle<int>(16, 21, 30, 30));
    CHECK(logo.getImage().getWidth() == beatrix::logoImage().getWidth());
    CHECK(logo.isVisible());
    CHECK_FALSE(wordmark.isVisible());
    CHECK(fileName.getX() == logo.getRight() + 16);
    CHECK(fileName.getWidth() > 0);
    const auto snapshot = bar.createComponentSnapshot(bar.getLocalBounds(), true, 1.0F);
    CHECK_FALSE(drawsLineBetween(snapshot, logo.getRight(), fileName.getX(), 36));
    // The pink bar of the mark sits 12.5 px into its 30 px box (x 20 of the mockup's 48).
    const auto pink = snapshot.getPixelAt(logo.getX() + 12, logo.getBounds().getCentreY());
    CHECK(pink.getRed() > 200);
    CHECK(pink.getGreen() < 100);
}

TEST_CASE("wide_transport_bar_shows_the_whole_logo")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1600, 72);
    auto& logo = child<juce::ImageComponent>(bar, "logo");
    auto& wordmark = child<juce::Label>(bar, "wordmark");
    auto& fileName = child<juce::Label>(bar, "projectFileName");

    // As in the mockup: the mark at the left edge, "beatrix" and a line before the file name.
    CHECK(logo.getBounds() == juce::Rectangle<int>(16, 21, 30, 30));
    CHECK(wordmark.isVisible());
    CHECK(wordmark.getX() == logo.getRight() + 10);
    CHECK(wordmark.getWidth() == 76);
    CHECK(fileName.getX() == wordmark.getRight() + 33);
    CHECK(fileName.getWidth() == 160);
}

TEST_CASE("wordmark_is_bold_cream_space_grotesk")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    const auto& wordmark = child<juce::Label>(bar, "wordmark");

    CHECK(wordmark.getText() == "beatrix");
    CHECK(wordmark.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::uiFontName);
    CHECK(wordmark.getFont().isBold());
    CHECK(wordmark.getFont().getHeight() == 21.0F);
    CHECK(wordmark.findColour(juce::Label::textColourId) == beatrix::colours::cream);
}

TEST_CASE("logo_line_separates_the_wordmark_from_the_file_name")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1600, 72);
    const auto lineX = child<juce::Label>(bar, "wordmark").getRight() + 16;

    const auto snapshot = bar.createComponentSnapshot(bar.getLocalBounds(), true, 1.0F);
    CHECK(snapshot.getPixelAt(lineX, 36) == beatrix::colours::line);
    CHECK(snapshot.getPixelAt(lineX, 21) != beatrix::colours::line); // the line is 28 px tall
    CHECK(snapshot.getPixelAt(lineX - 1, 36) != beatrix::colours::line);
}

TEST_CASE("wordmark_shows_once_the_file_name_has_its_full_width")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& wordmark = child<juce::Label>(bar, "wordmark");

    bar.setSize(1242, 72);
    CHECK_FALSE(wordmark.isVisible());
    bar.setSize(1243, 72);
    CHECK(wordmark.isVisible());
    CHECK(child<juce::Label>(bar, "projectFileName").getWidth() == 160);
}
