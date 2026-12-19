#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstddef>

#include "support/FakeTransport.h"

namespace
{
constexpr int rackWidth = beatrix::MainComponent::minimumWidth;
constexpr int channelCount = beatrix::Project::maxChannels;
constexpr int headerHeight = 44;
constexpr int footerHeight = 28;
constexpr int minimumRowHeight = 28;
constexpr int sidePadding = 20;
// The rack height at which the rows at their minimum height just fit.
constexpr int fittingHeight = headerHeight + (channelCount * minimumRowHeight) + footerHeight;
// Too short for the rows: they scroll.
constexpr int overflowingHeight = 150;

beatrix::Project projectWith(int channels)
{
    beatrix::Project project;
    while (project.channelCount() > channels)
    {
        project.removeChannel(project.channelCount() - 1);
    }
    return project;
}

struct ScrollFixture
{
    explicit ScrollFixture(int height, int channels = channelCount) : document(projectWith(channels))
    {
        rack.setSize(rackWidth, height);
    }

    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::ChannelRack rack{document, transport};
};

// The component's bounds in the rack's coordinates, whatever it sits in and however far it is scrolled.
juce::Rectangle<int> inRack(const juce::Component& rack, const juce::Component& component)
{
    return rack.getLocalArea(&component, component.getLocalBounds());
}

void scrollToBottom(juce::Viewport& viewport)
{
    viewport.setViewPosition(0, viewport.getViewedComponent()->getHeight());
}

// Whether the scrollbar is on screen now; Viewport::isVerticalScrollBarShown only says it is allowed to appear.
bool scrollBarVisible(juce::Viewport& viewport)
{
    return viewport.getVerticalScrollBar().isVisible();
}

juce::Component& stepNumber(beatrix::ChannelRack& rack, int step)
{
    auto* strip = rack.findChildWithID("stepNumbers");
    REQUIRE(strip != nullptr);
    auto* number = strip->findChildWithID("stepNumber" + juce::String(step));
    REQUIRE(number != nullptr);
    return *number;
}
} // namespace

TEST_CASE("rack_rows_viewport_holds_the_rows_under_the_header")
{
    ScrollFixture fixture(fittingHeight);
    auto& viewport = fixture.rack.rowsViewport();

    CHECK(viewport.getComponentID() == "rackRows");
    CHECK(fixture.rack.findChildWithID("rackRows") == &viewport);
    CHECK(viewport.getBounds() == juce::Rectangle<int>(0, headerHeight, rackWidth, fittingHeight - headerHeight));
    CHECK(viewport.isParentOf(&fixture.rack.stepCell(0, 0)));
    CHECK(viewport.isParentOf(&fixture.rack.addChannelButton()));
    CHECK_FALSE(viewport.isParentOf(&stepNumber(fixture.rack, 0)));
    CHECK_FALSE(viewport.isParentOf(&fixture.rack.title()));
}

TEST_CASE("scrollbar_appears_when_rows_overflow")
{
    ScrollFixture fixture(fittingHeight - 1);

    CHECK(scrollBarVisible(fixture.rack.rowsViewport()));
    CHECK_FALSE(fixture.rack.rowsViewport().getHorizontalScrollBar().isVisible());
}

TEST_CASE("no_scrollbar_when_rows_fit")
{
    for (const int height : {fittingHeight, 307, 500})
    {
        INFO("rack height " << height);
        ScrollFixture fixture(height);

        CHECK_FALSE(scrollBarVisible(fixture.rack.rowsViewport()));
        CHECK_FALSE(fixture.rack.rowsViewport().getHorizontalScrollBar().isVisible());
    }
}

TEST_CASE("default_project_needs_no_scrollbar_in_the_minimum_window")
{
    beatrix::MainComponent main;
    main.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::minimumHeight);

    CHECK_FALSE(scrollBarVisible(main.channelRack().rowsViewport()));
}

TEST_CASE("rows_keep_their_minimum_height_when_they_overflow")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;

    for (int channel = 1; channel < channelCount; ++channel)
    {
        CHECK(rack.stepCell(channel, 0).getY() - rack.stepCell(channel - 1, 0).getY() == minimumRowHeight);
    }
    // The rows and the button under them are the whole content.
    CHECK(rack.rowsViewport().getViewedComponent()->getHeight() == (channelCount * minimumRowHeight) + footerHeight);
}

TEST_CASE("rows_fill_the_viewport_when_they_fit")
{
    ScrollFixture fixture(307);
    auto& rack = fixture.rack;

    // (307 - 44 - 28) / 8 = 29 px per row, and the rest of the height goes to the footer.
    CHECK(rack.stepCell(1, 0).getY() - rack.stepCell(0, 0).getY() == 29);
    CHECK(rack.rowsViewport().getViewedComponent()->getHeight() == 307 - headerHeight);
}

TEST_CASE("add_button_sits_in_the_footer_under_the_last_row")
{
    for (const int height : {307, 400, overflowingHeight})
    {
        INFO("rack height " << height);
        ScrollFixture fixture(height);
        auto& rack = fixture.rack;
        const auto& content = *rack.rowsViewport().getViewedComponent();
        const auto button = rack.addChannelButton().getBounds();
        const auto lastCell = rack.stepCell(channelCount - 1, 0).getBounds();

        CHECK(content.getLocalBounds().contains(button));
        CHECK(button.getY() >= lastCell.getBottom());
    }
}

TEST_CASE("add_button_reachable_by_scrolling")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();
    const auto visible = viewport.getBounds();

    REQUIRE(scrollBarVisible(viewport));
    CHECK_FALSE(visible.contains(inRack(rack, rack.addChannelButton())));

    scrollToBottom(viewport);

    CHECK(visible.contains(inRack(rack, rack.addChannelButton())));
    CHECK(visible.contains(inRack(rack, rack.stepCell(channelCount - 1, 0))));
}

TEST_CASE("every_row_is_reachable_by_scrolling")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();

    for (int channel = 0; channel < channelCount; ++channel)
    {
        INFO("channel " << channel);
        const auto cell = rack.stepCell(channel, 0).getBounds();
        viewport.setViewPosition(0, cell.getY());
        CHECK(viewport.getBounds().contains(inRack(rack, rack.stepCell(channel, 0))));
    }
}

TEST_CASE("step_numbers_stay_fixed")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    std::array<juce::Rectangle<int>, beatrix::Project::defaultStepCount> before;
    for (int step = 0; step < beatrix::Project::defaultStepCount; ++step)
    {
        before.at(static_cast<std::size_t>(step)) = inRack(rack, stepNumber(rack, step));
    }
    const auto titleBefore = inRack(rack, rack.title());
    const auto cellBefore = inRack(rack, rack.stepCell(0, 0));

    scrollToBottom(rack.rowsViewport());

    CHECK(inRack(rack, rack.stepCell(0, 0)) != cellBefore); // the rows did scroll
    CHECK(inRack(rack, rack.title()) == titleBefore);
    for (int step = 0; step < beatrix::Project::defaultStepCount; ++step)
    {
        INFO("step " << step);
        CHECK(inRack(rack, stepNumber(rack, step)) == before.at(static_cast<std::size_t>(step)));
        CHECK(stepNumber(rack, step).getY() + stepNumber(rack, step).getHeight() <= headerHeight);
    }
}

TEST_CASE("step_numbers_stay_over_their_columns_beside_the_scrollbar")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();
    REQUIRE(scrollBarVisible(viewport));

    for (int step = 0; step < beatrix::Project::defaultStepCount; ++step)
    {
        INFO("step " << step);
        const auto cell = inRack(rack, rack.stepCell(0, step));
        const auto number = inRack(rack, stepNumber(rack, step));
        CHECK(number.getX() == cell.getX());
        CHECK(number.getWidth() == cell.getWidth());
    }
    // The grid ends at the padding of the area the scrollbar leaves, not under the scrollbar.
    const auto visibleWidth = viewport.getMaximumVisibleWidth();
    CHECK(visibleWidth < rackWidth);
    CHECK(visibleWidth - inRack(rack, rack.stepCell(0, beatrix::Project::defaultStepCount - 1)).getRight() ==
          sidePadding);
}

TEST_CASE("the_grid_uses_the_whole_width_without_a_scrollbar")
{
    ScrollFixture fixture(fittingHeight);
    auto& rack = fixture.rack;

    CHECK(rackWidth - inRack(rack, rack.stepCell(0, beatrix::Project::defaultStepCount - 1)).getRight() == sidePadding);
}

TEST_CASE("adding_a_channel_that_does_not_fit_shows_the_scrollbar")
{
    constexpr int sevenRowsHeight = headerHeight + (7 * minimumRowHeight) + footerHeight;
    ScrollFixture fixture(sevenRowsHeight, 7);
    REQUIRE_FALSE(scrollBarVisible(fixture.rack.rowsViewport()));

    REQUIRE(fixture.rack.addChannelButton().onClick != nullptr);
    fixture.rack.addChannelButton().onClick();

    CHECK(fixture.document.project().channelCount() == 8);
    CHECK(scrollBarVisible(fixture.rack.rowsViewport()));
}

TEST_CASE("removing_a_channel_hides_the_scrollbar_once_the_rows_fit")
{
    ScrollFixture fixture(fittingHeight - 1);
    REQUIRE(scrollBarVisible(fixture.rack.rowsViewport()));

    fixture.rack.removeChannel(channelCount - 1);

    CHECK_FALSE(scrollBarVisible(fixture.rack.rowsViewport()));
}

TEST_CASE("a_file_dragged_over_a_scrolled_row_targets_that_row")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    const juce::StringArray files("kick.wav");
    scrollToBottom(rack.rowsViewport());

    const auto lastRow = inRack(rack, rack.stepCell(channelCount - 1, 0)).getCentre();
    rack.fileDragEnter(files, lastRow.x, lastRow.y);
    CHECK(rack.dropTargetChannel() == channelCount - 1);

    const auto previousRow = inRack(rack, rack.stepCell(channelCount - 2, 0)).getCentre();
    rack.fileDragMove(files, previousRow.x, previousRow.y);
    CHECK(rack.dropTargetChannel() == channelCount - 2);

    rack.fileDragMove(files, lastRow.x, 5); // over the header, which does not scroll
    CHECK(rack.dropTargetChannel() == -1);
}

TEST_CASE("a_file_dropped_on_a_scrolled_row_loads_into_that_row")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    scrollToBottom(rack.rowsViewport());
    const auto lastRow = inRack(rack, rack.stepCell(channelCount - 1, 0)).getCentre();

    rack.filesDropped(juce::StringArray("snare.wav"), lastRow.x, lastRow.y);

    CHECK(fixture.document.project().channel(channelCount - 1).name() == "snare");
    CHECK(fixture.document.project().channel(0).name() != "snare");
}

TEST_CASE("the_drop_highlight_follows_the_scrolled_row")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    scrollToBottom(rack.rowsViewport());
    const auto lastRow = inRack(rack, rack.stepCell(channelCount - 1, 0)).getCentre();
    rack.fileDragEnter(juce::StringArray("kick.wav"), lastRow.x, lastRow.y);

    const auto image = rack.createComponentSnapshot(rack.getLocalBounds(), false, 1.0F);

    // Left of the label column, only the highlight paints on the row; the row above is not highlighted.
    CHECK(image.getPixelAt(5, lastRow.y).getAlpha() > 0);
    CHECK(image.getPixelAt(5, lastRow.y - minimumRowHeight).getAlpha() == 0);
    // The highlight stops under the header, even when its row starts above the viewport.
    CHECK(image.getPixelAt(5, headerHeight - 1).getAlpha() == 0);
}

TEST_CASE("the_drop_highlight_does_not_cover_the_header_of_a_row_scrolled_half_out")
{
    ScrollFixture fixture(overflowingHeight);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();
    viewport.setViewPosition(0, minimumRowHeight / 2); // the first row is half above the viewport
    const auto firstRow = inRack(rack, rack.stepCell(0, 0)).getCentre();
    rack.fileDragEnter(juce::StringArray("kick.wav"), firstRow.x, headerHeight + 1);
    REQUIRE(rack.dropTargetChannel() == 0);

    const auto image = rack.createComponentSnapshot(rack.getLocalBounds(), false, 1.0F);

    CHECK(image.getPixelAt(5, headerHeight - 1).getAlpha() == 0);
    CHECK(image.getPixelAt(5, headerHeight + 1).getAlpha() > 0);
}
