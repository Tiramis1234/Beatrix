#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>
#include <vector>

#include "support/FakeTransport.h"

namespace
{
constexpr int minimumWidth = beatrix::MainComponent::minimumWidth;
constexpr int minimumHeight = 307; // the rack's height in the main window's minimum size
constexpr int wideWidth = 1920;
constexpr int channelCount = beatrix::Project::maxChannels;
constexpr int componentsPerRow = 3; // channel number, name and instrument tag, besides the cells
constexpr int patternRowHeight = 22;
constexpr int sidePadding = 20;
constexpr int minimumCellWidth = 32;
constexpr int overflowingHeight = 150; // too short for the rows: they scroll vertically too

beatrix::Project projectWithSteps(int steps)
{
    beatrix::Project project;
    REQUIRE(project.setStepCount(steps));
    return project;
}

struct StepFixture
{
    explicit StepFixture(int steps = 16, int width = minimumWidth, int height = minimumHeight)
        : document(projectWithSteps(steps))
    {
        rack.setSize(width, height);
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

juce::Component& rowsContentOf(beatrix::ChannelRack& rack)
{
    auto* content = rack.rowsViewport().getViewedComponent();
    REQUIRE(content != nullptr);
    return *content;
}

juce::Component& stepNumbersOf(beatrix::ChannelRack& rack)
{
    auto* strip = rack.findChildWithID("stepNumbers");
    REQUIRE(strip != nullptr);
    return *strip;
}

juce::Label& stepNumber(beatrix::ChannelRack& rack, int step)
{
    auto* number = dynamic_cast<juce::Label*>(stepNumbersOf(rack).findChildWithID("stepNumber" + juce::String(step)));
    REQUIRE(number != nullptr);
    return *number;
}

juce::ComboBox& selectorOf(beatrix::ChannelRack& rack)
{
    auto* selector = dynamic_cast<juce::ComboBox*>(rack.findChildWithID("stepCount"));
    REQUIRE(selector != nullptr);
    return *selector;
}

void click(juce::Component& cell)
{
    auto* button = dynamic_cast<juce::Button*>(&cell);
    REQUIRE(button != nullptr);
    REQUIRE(button->onClick != nullptr);
    button->onClick();
}

bool horizontalBarVisible(beatrix::ChannelRack& rack)
{
    return rack.rowsViewport().getHorizontalScrollBar().isVisible();
}

bool verticalBarVisible(beatrix::ChannelRack& rack)
{
    return rack.rowsViewport().getVerticalScrollBar().isVisible();
}

void scrollRight(beatrix::ChannelRack& rack)
{
    auto& viewport = rack.rowsViewport();
    viewport.setViewPosition(viewport.getViewedComponent()->getWidth(), viewport.getViewPositionY());
}

void setStepCountOf(beatrix::ProjectDocument& document, int steps)
{
    document.modify([steps](beatrix::Project& project) { REQUIRE(project.setStepCount(steps)); });
}
} // namespace

TEST_CASE("step_selector_is_a_combo_box_with_the_four_lengths")
{
    StepFixture fixture;
    auto& selector = selectorOf(fixture.rack);

    CHECK(fixture.rack.isParentOf(&selector));
    CHECK(selector.isVisible());
    CHECK_FALSE(selector.isTextEditable());
    REQUIRE(selector.getNumItems() == 4);
    const std::vector<int> ids{16, 24, 32, 64};
    for (int index = 0; index < 4; ++index)
    {
        INFO("item " << index);
        CHECK(selector.getItemId(index) == ids.at(static_cast<std::size_t>(index)));
        CHECK(selector.getItemText(index) == juce::String(ids.at(static_cast<std::size_t>(index))) + " steps");
    }
}

TEST_CASE("step_selector_sits_in_the_header_under_the_title")
{
    StepFixture fixture;
    auto& rack = fixture.rack;
    const auto selector = inRack(rack, selectorOf(rack));

    CHECK(selector.getY() >= patternRowHeight);
    CHECK(selector.getBottom() <= 44);
    CHECK(selector.getX() == inRack(rack, rack.title()).getX());
    CHECK(selector.getRight() <= inRack(rack, stepNumber(rack, 0)).getX());
}

TEST_CASE("step_selector_shows_the_project_step_count")
{
    for (const int steps : beatrix::Project::allowedStepCounts)
    {
        INFO("steps " << steps);
        StepFixture fixture(steps);
        CHECK(selectorOf(fixture.rack).getSelectedId() == steps);
    }
}

TEST_CASE("step_selector_follows_changes_of_the_document")
{
    StepFixture fixture;
    auto& selector = selectorOf(fixture.rack);

    setStepCountOf(fixture.document, 32);
    CHECK(selector.getSelectedId() == 32);

    fixture.document.replace(projectWithSteps(24));
    CHECK(selector.getSelectedId() == 24);
}

TEST_CASE("step_selector_writes_the_model")
{
    StepFixture fixture;
    auto& selector = selectorOf(fixture.rack);

    for (const int steps : {24, 32, 64, 16})
    {
        INFO("steps " << steps);
        selector.setSelectedId(steps, juce::sendNotificationSync);
        CHECK(fixture.document.project().stepCount() == steps);
    }
}

TEST_CASE("step_selector_does_not_take_keyboard_focus")
{
    StepFixture fixture;

    CHECK_FALSE(selectorOf(fixture.rack).getWantsKeyboardFocus());
}

TEST_CASE("rack_shows_step_count_columns")
{
    for (const int steps : beatrix::Project::allowedStepCounts)
    {
        INFO("steps " << steps);
        StepFixture fixture(steps);
        auto& rack = fixture.rack;

        CHECK(rowsContentOf(rack).getNumChildComponents() == (channelCount * (componentsPerRow + steps)) + 1);
        CHECK(rack.stepCell(0, steps - 1).isVisible());
        CHECK(rack.stepCell(channelCount - 1, steps - 1).isVisible());
    }
}

TEST_CASE("rack_numbers_the_step_count_columns")
{
    for (const int steps : beatrix::Project::allowedStepCounts)
    {
        INFO("steps " << steps);
        StepFixture fixture(steps);
        auto& rack = fixture.rack;

        CHECK(stepNumbersOf(rack).getNumChildComponents() == steps);
        CHECK(stepNumber(rack, 0).getText() == "1");
        CHECK(stepNumber(rack, steps - 1).getText() == juce::String(steps));
        CHECK(stepNumbersOf(rack).findChildWithID("stepNumber" + juce::String(steps)) == nullptr);
    }
}

TEST_CASE("changing_the_step_count_rebuilds_the_columns")
{
    StepFixture fixture;
    auto& rack = fixture.rack;
    REQUIRE(stepNumbersOf(rack).getNumChildComponents() == 16);

    setStepCountOf(fixture.document, 32);

    CHECK(stepNumbersOf(rack).getNumChildComponents() == 32);
    CHECK(rowsContentOf(rack).getNumChildComponents() == (channelCount * (componentsPerRow + 32)) + 1);
    CHECK(rack.stepCell(3, 31).isVisible());

    setStepCountOf(fixture.document, 24);

    CHECK(stepNumbersOf(rack).getNumChildComponents() == 24);
    CHECK(rowsContentOf(rack).getNumChildComponents() == (channelCount * (componentsPerRow + 24)) + 1);
}

TEST_CASE("cells_beyond_the_first_sixteen_write_their_step")
{
    StepFixture fixture(64);
    auto& rack = fixture.rack;

    click(rack.stepCell(2, 40));
    click(rack.stepCell(5, 63));

    const auto& project = fixture.document.project();
    CHECK(project.channel(2).pattern().isStepOn(40));
    CHECK(project.channel(5).pattern().isStepOn(63));
    CHECK_FALSE(project.channel(2).pattern().isStepOn(41));
}

TEST_CASE("hidden_steps_show_again_when_the_pattern_gets_longer")
{
    StepFixture fixture(64);
    auto& rack = fixture.rack;
    click(rack.stepCell(1, 40));
    setStepCountOf(fixture.document, 16);
    CHECK(fixture.document.project().channel(1).pattern().isStepOn(40)); // kept, though not shown

    setStepCountOf(fixture.document, 64);

    auto* cell = dynamic_cast<beatrix::StepCell*>(&rack.stepCell(1, 40));
    REQUIRE(cell != nullptr);
    CHECK(cell->isStepOn());
}

TEST_CASE("cells_follow_the_model_after_the_step_count_changes")
{
    StepFixture fixture;
    auto& rack = fixture.rack;
    fixture.document.modify(
        [](beatrix::Project& project)
        {
            project.setStepCount(32);
            project.channel(0).pattern().setStep(20, true);
        });

    auto* on = dynamic_cast<beatrix::StepCell*>(&rack.stepCell(0, 20));
    auto* off = dynamic_cast<beatrix::StepCell*>(&rack.stepCell(0, 21));
    REQUIRE(on != nullptr);
    REQUIRE(off != nullptr);
    CHECK(on->isStepOn());
    CHECK_FALSE(off->isStepOn());
}

TEST_CASE("sixteen_steps_fit_the_minimum_width_without_a_horizontal_scrollbar")
{
    StepFixture fixture(16);

    CHECK_FALSE(horizontalBarVisible(fixture.rack));
    beatrix::MainComponent main;
    main.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::minimumHeight);
    CHECK_FALSE(main.channelRack().rowsViewport().getHorizontalScrollBar().isVisible());
}

TEST_CASE("horizontal_scrollbar_appears_when_the_columns_do_not_fit")
{
    for (const int steps : {24, 32, 64})
    {
        INFO("steps " << steps);
        StepFixture fixture(steps);

        CHECK(horizontalBarVisible(fixture.rack));
        CHECK_FALSE(verticalBarVisible(fixture.rack)); // the rows still fit, with the scrollbar's height taken off
    }
}

TEST_CASE("a_wide_rack_fits_24_and_32_steps_but_not_64")
{
    StepFixture shorter(24, wideWidth);
    StepFixture medium(32, wideWidth);
    StepFixture longest(64, wideWidth);

    CHECK_FALSE(horizontalBarVisible(shorter.rack));
    CHECK_FALSE(horizontalBarVisible(medium.rack));
    CHECK(horizontalBarVisible(longest.rack));
}

TEST_CASE("the_grid_fills_the_width_when_it_fits")
{
    StepFixture fixture(24, wideWidth);
    auto& rack = fixture.rack;

    CHECK(wideWidth - inRack(rack, rack.stepCell(0, 23)).getRight() == sidePadding);
    CHECK(inRack(rack, rack.stepCell(0, 0)).getWidth() > minimumCellWidth);
}

TEST_CASE("cells_keep_their_minimum_width_when_they_scroll")
{
    StepFixture fixture(64);
    auto& rack = fixture.rack;

    for (int step = 0; step < 64; ++step)
    {
        INFO("step " << step);
        CHECK(rack.stepCell(0, step).getWidth() == minimumCellWidth);
    }
    CHECK(rowsContentOf(rack).getWidth() > minimumWidth);
}

TEST_CASE("last_column_is_reachable_by_scrolling_right")
{
    StepFixture fixture(24);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();
    const auto visible = viewport.getBounds();
    REQUIRE(horizontalBarVisible(rack));
    CHECK_FALSE(visible.contains(inRack(rack, rack.stepCell(0, 23))));

    scrollRight(rack);

    CHECK(visible.contains(inRack(rack, rack.stepCell(0, 23))));
    CHECK(viewport.getMaximumVisibleWidth() - inRack(rack, rack.stepCell(0, 23)).getRight() == sidePadding);
}

TEST_CASE("step_numbers_scroll_with_their_columns")
{
    StepFixture fixture(32);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();
    const auto numberY = inRack(rack, stepNumber(rack, 0)).getY();

    for (const int x : {0, 100, 333, viewport.getViewedComponent()->getWidth()})
    {
        viewport.setViewPosition(x, 0);
        INFO("view x " << viewport.getViewPositionX());
        for (int step = 0; step < 32; ++step)
        {
            INFO("step " << step);
            const auto cell = inRack(rack, rack.stepCell(0, step));
            const auto number = inRack(rack, stepNumber(rack, step));
            CHECK(number.getX() == cell.getX());
            CHECK(number.getWidth() == cell.getWidth());
            CHECK(number.getY() == numberY);
        }
    }
}

TEST_CASE("step_numbers_stay_in_the_header_when_the_rows_scroll_both_ways")
{
    StepFixture fixture(32, minimumWidth, overflowingHeight);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();
    REQUIRE(horizontalBarVisible(rack));
    REQUIRE(verticalBarVisible(rack));
    const auto numberY = inRack(rack, stepNumber(rack, 0)).getY();

    viewport.setViewPosition(200, viewport.getViewedComponent()->getHeight());

    for (int step = 0; step < 32; ++step)
    {
        INFO("step " << step);
        const auto number = inRack(rack, stepNumber(rack, step));
        CHECK(number.getY() == numberY);
        CHECK(number.getX() == inRack(rack, rack.stepCell(0, step)).getX());
    }
}

TEST_CASE("step_numbers_are_not_part_of_the_scrolled_rows")
{
    StepFixture fixture(24);
    auto& rack = fixture.rack;

    CHECK_FALSE(rack.rowsViewport().isParentOf(&stepNumber(rack, 0)));
    CHECK(rack.isParentOf(&stepNumber(rack, 0)));
    bool interceptsSelf = true;
    bool interceptsChildren = true;
    stepNumbersOf(rack).getInterceptsMouseClicks(interceptsSelf, interceptsChildren);
    CHECK_FALSE(interceptsSelf);
    CHECK_FALSE(interceptsChildren);
}

TEST_CASE("every_row_and_the_add_button_stay_reachable_with_the_horizontal_scrollbar")
{
    StepFixture fixture(64);
    auto& rack = fixture.rack;
    auto& viewport = rack.rowsViewport();
    const auto visible = viewport.getBounds();

    // The scrollbar takes its height off the rows, which still share what is left.
    REQUIRE_FALSE(verticalBarVisible(rack));
    CHECK(viewport.getMaximumVisibleHeight() < visible.getHeight());
    CHECK(rowsContentOf(rack).getHeight() == viewport.getMaximumVisibleHeight());
    CHECK(rowsContentOf(rack).getLocalBounds().contains(rack.addChannelButton().getBounds()));
}

TEST_CASE("playhead_highlights_only_steps_inside_the_step_count")
{
    beatrix::ProjectDocument document(projectWithSteps(16));
    beatrix::test::FakeTransport transport;
    transport.step = 16; // the first step the 16 step pattern does not have
    beatrix::ChannelRack rack(document, transport);
    rack.setSize(minimumWidth, minimumHeight);
    CHECK(rack.highlightedStep() == -1);

    setStepCountOf(document, 24);
    juce::Timer::callPendingTimersSynchronously();
    for (int attempt = 0; attempt < 100 && rack.highlightedStep() != 16; ++attempt)
    {
        juce::Thread::sleep(10);
        juce::Timer::callPendingTimersSynchronously();
    }

    CHECK(rack.highlightedStep() == 16);
}

TEST_CASE("drop_highlight_and_header_are_unchanged_by_a_wider_grid")
{
    StepFixture fixture(64);
    auto& rack = fixture.rack;

    rack.fileDragEnter({"kick.wav"}, 400, 100);

    CHECK(rack.dropTargetChannel() >= 0);
    CHECK(inRack(rack, rack.title()).getY() == 0);
    CHECK(inRack(rack, rack.patternLabel()).getY() == 0);
    CHECK(inRack(rack, stepNumber(rack, 0)).getY() == patternRowHeight);
}
