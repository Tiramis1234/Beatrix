#include <beatrix/gui/ChannelRack.h>

#include <utility>

namespace beatrix
{
namespace
{
constexpr int sidePadding = 20;
constexpr int labelColumnWidth = 250;
constexpr int headerHeight = 44;
constexpr int cellGap = 4;
constexpr int groupGap = 10; // before steps 5, 9 and 13, so the groups of four stand apart
constexpr int stepsPerGroup = 4;
constexpr int cellMarginY = 8;

constexpr int gapBefore(int step)
{
    return step > 0 && (step % stepsPerGroup) == 0 ? groupGap : cellGap;
}

constexpr int gapsWidth()
{
    int width = 0;
    for (int step = 1; step < stepsPerPattern; ++step)
    {
        width += gapBefore(step);
    }
    return width;
}

// The left edge of `step` inside the steps area, which starts at `stepsAreaX`.
int cellX(int stepsAreaX, int cellWidth, int step)
{
    int x = stepsAreaX;
    for (int index = 1; index <= step; ++index)
    {
        x += cellWidth + gapBefore(index);
    }
    return x;
}
} // namespace

ChannelRack::ChannelRack(ProjectDocument& document) : document_(document)
{
    rebuildRows(document_.project());
}

ChannelRack::~ChannelRack() = default;

juce::Component& ChannelRack::stepCell(int channel, int step)
{
    jassert(channel >= 0 && channel < static_cast<int>(rows_.size()));
    jassert(step >= 0 && step < stepsPerPattern);
    return *rows_.at(static_cast<std::size_t>(channel)).cells.at(static_cast<std::size_t>(step));
}

void ChannelRack::resized()
{
    auto stepsArea = getLocalBounds().reduced(sidePadding, 0);
    stepsArea.removeFromLeft(labelColumnWidth);

    // At construction the rack has no size yet; the layout follows with the first resize.
    if (rows_.empty() || getHeight() <= headerHeight)
    {
        return;
    }

    const auto rows = static_cast<int>(rows_.size());
    const auto cellWidth = (stepsArea.getWidth() - gapsWidth()) / stepsPerPattern;
    const auto rowHeight = (getHeight() - headerHeight) / rows;

    for (int channel = 0; channel < rows; ++channel)
    {
        const auto rowTop = headerHeight + (channel * rowHeight);
        auto& cells = rows_[static_cast<std::size_t>(channel)].cells;
        for (int step = 0; step < stepsPerPattern; ++step)
        {
            cells[static_cast<std::size_t>(step)]->setBounds(cellX(stepsArea.getX(), cellWidth, step),
                                                             rowTop + cellMarginY, cellWidth,
                                                             rowHeight - (cellMarginY * 2));
        }
    }
}

void ChannelRack::projectChanged(const Project& project)
{
    juce::ignoreUnused(project);
}

void ChannelRack::rebuildRows(const Project& project)
{
    rows_.clear();
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        Row row;
        for (auto& cell : row.cells)
        {
            cell = std::make_unique<StepCell>();
            addAndMakeVisible(*cell);
        }
        rows_.push_back(std::move(row));
    }
    resized();
}
} // namespace beatrix
