#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/StepCell.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace
{
// The rack is 307 px tall in the main window at its minimum size (640 - 72 transport = 568, split 450:830).
constexpr int rackHeight = 307;
constexpr int stepCount = beatrix::stepsPerPattern;
constexpr int channelCount = 8;

// The grid geometry with the rack at that size: 20 px side padding, a 250 px label column, 4 px between
// cells and 10 px before every fourth step.
constexpr int sidePadding = 20;
constexpr int firstCellX = 270;
constexpr int cellWidth = 41;
constexpr int gap = 4;
constexpr int groupGap = 10;
constexpr int headerHeight = 44;
constexpr int firstCellY = 52;
constexpr int rowHeight = 32;
constexpr int cellHeight = 16;

struct RackFixture
{
    beatrix::ProjectDocument document;
    beatrix::ChannelRack rack{document};
};

int gapBefore(int step)
{
    return step % 4 == 0 ? groupGap : gap;
}

int expectedCellX(int step)
{
    return firstCellX + (step * (cellWidth + gap)) + (step / 4) * (groupGap - gap);
}

std::vector<juce::Component*> cellsOf(beatrix::ChannelRack& rack, int channel)
{
    std::vector<juce::Component*> cells;
    for (int step = 0; step < stepCount; ++step)
    {
        cells.push_back(&rack.stepCell(channel, step));
    }
    return cells;
}
} // namespace

TEST_CASE("rack_shows_one_row_per_channel_and_16_steps")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    REQUIRE(fixture.document.project().channelCount() == channelCount);

    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            INFO("channel " << channel << ", step " << step);
            auto& cell = rack.stepCell(channel, step);

            CHECK(dynamic_cast<beatrix::StepCell*>(&cell) != nullptr);
            CHECK(cell.isVisible());
            CHECK(rack.isParentOf(&cell));
            CHECK(rack.getLocalBounds().contains(cell.getBounds()));

            CHECK(cell.getX() == expectedCellX(step));
            CHECK(cell.getWidth() == cellWidth);
            CHECK(cell.getY() == firstCellY + (channel * rowHeight));
            CHECK(cell.getHeight() == cellHeight);
        }
    }

    // Every row has the same cell width and gaps: 4 px, and 10 px before steps 5, 9 and 13.
    for (int channel = 0; channel < channelCount; ++channel)
    {
        const auto cells = cellsOf(rack, channel);
        for (int step = 1; step < stepCount; ++step)
        {
            INFO("channel " << channel << ", step " << step);
            CHECK(cells[static_cast<std::size_t>(step)]->getX() -
                      cells[static_cast<std::size_t>(step - 1)]->getRight() ==
                  gapBefore(step));
            CHECK_FALSE(cells[static_cast<std::size_t>(step)]->getBounds().intersects(
                cells[static_cast<std::size_t>(step - 1)]->getBounds()));
        }
        CHECK(cells.front()->getWidth() == cells.back()->getWidth());
    }

    // The last cell keeps the right padding, and the rows do not overlap either.
    CHECK(rack.getWidth() - rack.stepCell(0, stepCount - 1).getRight() == sidePadding);
    for (int channel = 1; channel < channelCount; ++channel)
    {
        CHECK_FALSE(rack.stepCell(channel, 0).getBounds().intersects(rack.stepCell(channel - 1, 0).getBounds()));
    }
    CHECK(headerHeight + (channelCount * rowHeight) <= rack.getHeight());
}
