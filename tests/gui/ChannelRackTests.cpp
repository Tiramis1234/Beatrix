#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/StepCell.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include "support/FakeTransport.h"

namespace
{
// The rack is 307 px tall in the main window at its minimum size (640 - 72 transport = 568, split 450:830).
constexpr int rackHeight = 307;
constexpr int stepCount = beatrix::Project::defaultStepCount;
constexpr int channelCount = 8;

// The grid geometry with the rack at that size: 20 px side padding, a 250 px label column, 4 px between
// cells and 10 px before every fourth step.
constexpr int sidePadding = 20;
constexpr int firstCellX = 270;
constexpr int labelColumnWidth = 250;
constexpr int cellWidth = 41;
constexpr int groupSize = 4;
constexpr int gap = 4;
constexpr int groupGap = 10;
constexpr int headerHeight = 44;
constexpr int firstCellY = 52;
constexpr int footerHeight = 28;   // under the rows, for the Add channel button
constexpr int rowHeight = 29;      // (307 - 44 - 28) / 8
constexpr int rackCellHeight = 13; // a row without the 8 px margin above and below its cell
constexpr int cellHeight = 16;     // the size the tests give a cell of their own

// One row holds a number label, a name label, an instrument tag and 16 cells, and sits in the rows viewport with the
// Add channel button; the rack itself holds the strip of step numbers, the title, the pattern label, the Steps selector
// and the viewport.
constexpr int componentsPerRow = 3 + stepCount;
constexpr int rackComponents = 5;

// The playhead moves on the audio thread, so the rack polls it from a timer. This lets that timer fire
// without running the message loop and gives up after a second.
template <typename Condition>
bool waitForTimer(Condition condition)
{
    for (int attempt = 0; attempt < 100 && !condition(); ++attempt)
    {
        juce::Thread::sleep(10);
        juce::Timer::callPendingTimersSynchronously();
    }
    return condition();
}

struct RackFixture
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::ChannelRack rack{document, transport};
};

struct ChangeCounter final : beatrix::ProjectDocument::Listener
{
    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++changes;
    }

    int changes = 0;
};

// Counts repaint requests through a cached image. The component owns the image, so this object is never deleted here.
struct RepaintCounter final : juce::CachedComponentImage
{
    explicit RepaintCounter(int& repaints) : repaints_(&repaints)
    {
    }

    void paint(juce::Graphics& /*g*/) override
    {
    }

    bool invalidateAll() override
    {
        ++(*repaints_);
        return true;
    }

    bool invalidate(const juce::Rectangle<int>& /*area*/) override
    {
        ++(*repaints_);
        return true;
    }

    void releaseResources() override
    {
    }

    int* repaints_;
};

// Installing a cached image repaints the component once, so the counter starts from zero afterwards.
void countRepaints(juce::Component& component, int& repaints)
{
    component.setCachedComponentImage(new RepaintCounter(repaints));
    repaints = 0;
}

int gapBefore(int step)
{
    return step % groupSize == 0 ? groupGap : gap;
}

int expectedCellX(int step)
{
    return firstCellX + (step * (cellWidth + gap)) + ((step / groupSize) * (groupGap - gap));
}

int gapsWidth()
{
    int width = 0;
    for (int step = 1; step < stepCount; ++step)
    {
        width += gapBefore(step);
    }
    return width;
}

// The grid shares the width available to the 16 columns, so the widths differ by at most one pixel.
struct Column
{
    int left;
    int width;
};

std::array<Column, stepCount> expectedColumns(int rackWidth)
{
    const auto available = rackWidth - (2 * sidePadding) - labelColumnWidth - gapsWidth();
    std::array<Column, stepCount> columns{};
    int left = sidePadding + labelColumnWidth;
    for (int step = 0; step < stepCount; ++step)
    {
        const auto width = (((step + 1) * available) / stepCount) - ((step * available) / stepCount);
        columns.at(static_cast<std::size_t>(step)) = {.left = left, .width = width};
        left += width + gapBefore(step + 1);
    }
    return columns;
}

// 1024 to 1040 covers every remainder of the 16 columns; 1366 and 1920 are common window widths.
const std::array<int, 19> rackWidths{1024, 1025, 1026, 1027, 1028, 1029, 1030, 1031, 1032, 1033,
                                     1034, 1035, 1036, 1037, 1038, 1039, 1040, 1366, 1920};

std::vector<juce::Component*> cellsOf(beatrix::ChannelRack& rack, int channel)
{
    std::vector<juce::Component*> cells;
    cells.reserve(static_cast<std::size_t>(stepCount));
    for (int step = 0; step < stepCount; ++step)
    {
        cells.push_back(&rack.stepCell(channel, step));
    }
    return cells;
}

juce::Component& cellAt(beatrix::ChannelRack& rack, int channel, int step)
{
    return rack.stepCell(channel, step);
}

// The component's bounds in the rack's coordinates: the rows sit in the rack's scrolling viewport, under the header.
juce::Rectangle<int> inRack(const beatrix::ChannelRack& rack, const juce::Component& component)
{
    return rack.getLocalArea(&component, component.getLocalBounds());
}

// What the viewport scrolls: the rows and the Add channel button.
juce::Component& rowsContentOf(beatrix::ChannelRack& rack)
{
    return *rack.rowsViewport().getViewedComponent();
}

juce::Label& numberLabelOf(beatrix::ChannelRack& rack, int channel)
{
    auto* label =
        dynamic_cast<juce::Label*>(rowsContentOf(rack).findChildWithID("channelNumber" + juce::String(channel)));
    REQUIRE(label != nullptr);
    return *label;
}

juce::Label& stepNumberLabelOf(beatrix::ChannelRack& rack, int step)
{
    auto* strip = rack.findChildWithID("stepNumbers");
    REQUIRE(strip != nullptr);
    auto* label = dynamic_cast<juce::Label*>(strip->findChildWithID("stepNumber" + juce::String(step)));
    REQUIRE(label != nullptr);
    return *label;
}

// The pattern label of the mockup; only the channel count changes.
juce::String patternText(int channels)
{
    return juce::String(juce::CharPointer_UTF8("Pattern 1 \xc2\xb7 1/16 \xc2\xb7 ")) + juce::String(channels) +
           " / 8 channels";
}

juce::Button& tagOf(beatrix::ChannelRack& rack, int channel)
{
    auto* tag = dynamic_cast<juce::Button*>(&rack.instrumentTag(channel));
    REQUIRE(tag != nullptr);
    return *tag;
}

juce::Button& buttonOf(juce::Component& cell)
{
    auto* button = dynamic_cast<juce::Button*>(&cell);
    REQUIRE(button != nullptr);
    return *button;
}

// getComponentAt finds a child only while the rack is visible; this is the one place that makes it so.
juce::Component* componentAt(beatrix::ChannelRack& rack, juce::Point<int> position)
{
    rack.setVisible(true);
    return rack.getComponentAt(position);
}

// A real click through the mouse handlers.
// Button::mouseUp fires the click synchronously when the press was down and over the button, so no window is needed.
void clickAt(beatrix::ChannelRack& rack, juce::Point<int> position)
{
    auto* target = componentAt(rack, position);
    REQUIRE(target != nullptr);

    const auto local = target->getLocalPoint(&rack, position).toFloat();
    const auto now = juce::Time::getCurrentTime();
    const juce::MouseEvent event{juce::Desktop::getInstance().getMainMouseSource(),
                                 local,
                                 juce::ModifierKeys{},
                                 1.0F,
                                 0.0F,
                                 0.0F,
                                 0.0F,
                                 0.0F,
                                 target,
                                 target,
                                 now,
                                 local,
                                 now,
                                 1,
                                 false};
    target->mouseDown(event);
    target->mouseUp(event);
}

void checkFont(const juce::Font& font, const juce::String& typeface, float height, bool bold)
{
    CHECK(font.getTypefaceName() == typeface);
    CHECK(font.getHeight() == height);
    CHECK(font.isBold() == bold);
}

juce::Colour centrePixelOf(juce::Component& component)
{
    const auto image = component.createComponentSnapshot(component.getLocalBounds(), false, 1.0F);
    return image.getPixelAt(component.getWidth() / 2, component.getHeight() / 2);
}

// The colour of a cell painted in the given button state, without a window or a snapshot.
juce::Colour paintedCentre(beatrix::StepCell& cell, bool highlighted, bool down)
{
    juce::Image image(juce::Image::ARGB, cell.getWidth(), cell.getHeight(), true);

    {
        // The graphics context flushes on destruction, so it must be gone before the pixel is read.
        juce::Graphics g(image);
        cell.paintButton(g, highlighted, down);
    }

    return image.getPixelAt(cell.getWidth() / 2, cell.getHeight() / 2);
}

// How many steps of `channel` are on.
int stepsOnIn(const beatrix::Project& project, int channel)
{
    int on = 0;
    for (int step = 0; step < stepCount; ++step)
    {
        if (project.channel(channel).pattern().isStepOn(step))
        {
            ++on;
        }
    }
    return on;
}

void checkCellIsInTheGrid(beatrix::ChannelRack& rack, int channel, int step)
{
    INFO("channel " << channel << ", step " << step);
    auto& cell = cellAt(rack, channel, step);
    CHECK(dynamic_cast<beatrix::StepCell*>(&cell) != nullptr);
    CHECK(cell.isVisible());
    CHECK(rack.isParentOf(&cell));
    CHECK(rack.getLocalBounds().contains(inRack(rack, cell)));
}

void checkCellBounds(beatrix::ChannelRack& rack, int channel, int step)
{
    INFO("channel " << channel << ", step " << step);
    auto& cell = cellAt(rack, channel, step);
    CHECK(cell.getX() == expectedCellX(step));
    CHECK(cell.getWidth() == cellWidth);
    CHECK(inRack(rack, cell).getY() == firstCellY + (channel * rowHeight));
    CHECK(cell.getHeight() == rackCellHeight);
}

void checkRowSpacing(beatrix::ChannelRack& rack, int channel)
{
    const auto cells = cellsOf(rack, channel);
    for (std::size_t step = 1; step < cells.size(); ++step)
    {
        INFO("channel " << channel << ", step " << step);
        const auto& previous = cells.at(step - 1);
        const auto& current = cells.at(step);
        CHECK(current->getX() - previous->getRight() == gapBefore(static_cast<int>(step)));
        CHECK_FALSE(current->getBounds().intersects(previous->getBounds()));
        CHECK(current->getWidth() == previous->getWidth());
    }
}

void checkNumberLabel(beatrix::ChannelRack& rack, int channel)
{
    INFO("channel " << channel);
    auto& number = numberLabelOf(rack, channel);
    CHECK(number.getText() == juce::String(channel + 1).paddedLeft('0', 2));
    checkFont(number.getFont(), beatrix::BeatrixLookAndFeel::monoFontName, 11.0F, false);
    CHECK(number.findColour(juce::Label::textColourId) == beatrix::colours::muted);
}

void checkNameLabel(beatrix::ChannelRack& rack, const beatrix::ProjectDocument& document, int channel)
{
    INFO("channel " << channel);
    auto& name = rack.channelName(channel);
    CHECK(name.getText() == document.project().channel(channel).name());
    checkFont(name.getFont(), beatrix::BeatrixLookAndFeel::uiFontName, 15.0F, false);
    CHECK(name.findColour(juce::Label::textColourId) == beatrix::colours::cream);
}

void checkTag(beatrix::ChannelRack& rack, int channel, const juce::String& expectedText)
{
    INFO("channel " << channel);
    auto& tag = tagOf(rack, channel);
    CHECK(tag.getButtonText() == expectedText);
    CHECK(tag.findColour(juce::TextButton::textColourOffId) == beatrix::colours::muted);
    CHECK(tag.isVisible());
    CHECK(rack.isParentOf(&tag));
    CHECK(rack.getLocalBounds().contains(inRack(rack, tag)));
}

// Number, name and tag sit in the label column, in that order, left of the first cell.
void checkLabelColumnOrder(beatrix::ChannelRack& rack)
{
    auto& number = numberLabelOf(rack, 0);
    auto& name = rack.channelName(0);
    auto& tag = tagOf(rack, 0);

    CHECK(number.getX() < name.getX());
    CHECK(name.getRight() <= tag.getX());
    CHECK(tag.getRight() <= rack.stepCell(0, 0).getX());
    CHECK(number.getY() == name.getY());
    CHECK(tag.getY() + (tag.getHeight() / 2) == number.getY() + (number.getHeight() / 2));
}

void checkTagOutline(beatrix::ChannelRack& rack)
{
    auto& tag = tagOf(rack, 0);
    const auto image = tag.createComponentSnapshot(tag.getLocalBounds(), false, 1.0F);
    CHECK(image.getPixelAt(0, tag.getHeight() / 2) == beatrix::colours::line);
    CHECK(image.getPixelAt(tag.getWidth() / 2, 0) == beatrix::colours::line);
    CHECK(image.getPixelAt(0, 0).getAlpha() == 0); // the corner is rounded
}

void checkStepNumberStyle(beatrix::ChannelRack& rack, int step)
{
    INFO("step " << step);
    auto& label = stepNumberLabelOf(rack, step);
    const bool everyFourth = (step % groupSize) == 0;
    CHECK(label.getText() == juce::String(step + 1));
    checkFont(label.getFont(), beatrix::BeatrixLookAndFeel::monoFontName, 10.0F, everyFourth);
    CHECK(label.findColour(juce::Label::textColourId) ==
          (everyFourth ? beatrix::colours::cream : beatrix::colours::muted));
}

void checkStepNumberIsInTheHeader(beatrix::ChannelRack& rack, int step)
{
    INFO("step " << step);
    auto& label = stepNumberLabelOf(rack, step);
    CHECK(label.isVisible());
    CHECK(rack.isParentOf(&label));
    CHECK(rack.getLocalBounds().contains(label.getBounds()));
}

// The number sits above its column.
void checkStepNumberIsOverTheColumn(beatrix::ChannelRack& rack, int step)
{
    INFO("step " << step);
    auto& label = stepNumberLabelOf(rack, step);
    const auto& cell = cellAt(rack, 0, step);
    CHECK(label.getX() == cell.getX());
    CHECK(label.getWidth() == cell.getWidth());
    CHECK(label.getBottom() <= inRack(rack, cell).getY());
}

// Every channel except `edited` still has all of its steps off.
void checkOtherChannelsAreOff(const beatrix::Project& project, int edited)
{
    for (int channel = 0; channel < channelCount; ++channel)
    {
        if (channel != edited)
        {
            CHECK(stepsOnIn(project, channel) == 0);
        }
    }
}

// The inactive shading runs in groups of four: line for 1-4 and 9-12, panel for 5-8 and 13-16.
void checkInactiveShading(beatrix::ChannelRack& rack, int channel)
{
    CHECK(centrePixelOf(cellAt(rack, channel, 0)) == beatrix::colours::line);
    CHECK(centrePixelOf(cellAt(rack, channel, 4)) == beatrix::colours::panel);
    CHECK(centrePixelOf(cellAt(rack, channel, 8)) == beatrix::colours::line);
    CHECK(centrePixelOf(cellAt(rack, channel, 12)) == beatrix::colours::panel);
}

// The colour a cell paints outside the playing column: the accent when on, the group of four otherwise.
juce::Colour baseColourOf(const beatrix::StepCell& cell, int step)
{
    if (cell.isStepOn())
    {
        return beatrix::colours::accent;
    }
    return ((step / groupSize) % 2) == 0 ? beatrix::colours::line : beatrix::colours::panel;
}

// Inside the playing column an on step is the bright accent and an off step a warm line, whatever its group of four.
void checkColumnIsHighlighted(beatrix::ChannelRack& rack, int step, int channels)
{
    for (int channel = 0; channel < channels; ++channel)
    {
        INFO("channel " << channel << ", highlighted step " << step);
        const auto on = dynamic_cast<beatrix::StepCell&>(cellAt(rack, channel, step)).isStepOn();
        CHECK(centrePixelOf(cellAt(rack, channel, step)) ==
              (on ? beatrix::colours::accentPlaying : beatrix::colours::linePlaying));
    }
}

void checkColumnIsNotHighlighted(beatrix::ChannelRack& rack, int step, int channels)
{
    for (int channel = 0; channel < channels; ++channel)
    {
        INFO("channel " << channel << ", step " << step);
        auto& cell = dynamic_cast<beatrix::StepCell&>(cellAt(rack, channel, step));
        CHECK(centrePixelOf(cell) == baseColourOf(cell, step));
    }
}

void checkNoColumnIsHighlighted(beatrix::ChannelRack& rack, int channels)
{
    for (int step = 0; step < stepCount; ++step)
    {
        checkColumnIsNotHighlighted(rack, step, channels);
    }
}

void checkAllCellsInside(beatrix::ChannelRack& rack, int channels)
{
    for (int channel = 0; channel < channels; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            CHECK(rack.getLocalBounds().contains(inRack(rack, cellAt(rack, channel, step))));
        }
    }
}

void checkChangedStepsShowTheModel(beatrix::ChannelRack& rack, const beatrix::ProjectDocument& document)
{
    CHECK(dynamic_cast<beatrix::StepCell&>(cellAt(rack, 1, 3)).isStepOn());
    CHECK_FALSE(dynamic_cast<beatrix::StepCell&>(cellAt(rack, 1, 2)).isStepOn());
    CHECK(dynamic_cast<beatrix::StepCell&>(cellAt(rack, 5, 9)).isStepOn());
    CHECK(stepsOnIn(document.project(), 1) == 1);
    CHECK(stepsOnIn(document.project(), 5) == 1);
    CHECK(centrePixelOf(cellAt(rack, 1, 3)) == beatrix::colours::accent);
}

void checkChangedLabelsShowTheModel(beatrix::ChannelRack& rack)
{
    CHECK(rack.channelName(3).getText() == "Clap");
    CHECK(tagOf(rack, 2).getButtonText() == "SYN");
    CHECK(tagOf(rack, 1).getButtonText() == "SMP");
}

void checkRowsWereRebuilt(beatrix::ChannelRack& rack, const beatrix::ProjectDocument& document)
{
    REQUIRE(document.project().channelCount() == channelCount - 1);
    CHECK(rack.getNumChildComponents() == rackComponents);
    CHECK(rowsContentOf(rack).getNumChildComponents() == ((channelCount - 1) * componentsPerRow) + 1);
    CHECK(rack.channelName(6).getText() == "Channel 7");
    CHECK(dynamic_cast<beatrix::StepCell&>(cellAt(rack, 5, 9)).isStepOn()); // the state survives the rebuild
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
            checkCellIsInTheGrid(rack, channel, step);
            checkCellBounds(rack, channel, step);
        }
    }

    for (int channel = 0; channel < channelCount; ++channel)
    {
        checkRowSpacing(rack, channel);
    }

    // The last cell keeps the right padding, and the rows do not overlap either.
    CHECK(rack.getWidth() - rack.stepCell(0, stepCount - 1).getRight() == sidePadding);
    for (int channel = 1; channel < channelCount; ++channel)
    {
        CHECK_FALSE(cellAt(rack, channel, 0).getBounds().intersects(cellAt(rack, channel - 1, 0).getBounds()));
    }
    CHECK(headerHeight + (channelCount * rowHeight) + footerHeight <= rack.getHeight());
}

TEST_CASE("row_shows_number_name_and_instrument_tag")
{
    beatrix::ProjectDocument document;
    document.modify(
        [](beatrix::Project& project)
        {
            project.channel(5).setName("Bass");
            project.channel(5).setInstrument(beatrix::InstrumentType::synth);
        });

    beatrix::test::FakeTransport transport;
    beatrix::ChannelRack rack(document, transport);
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    for (int channel = 0; channel < channelCount; ++channel)
    {
        checkNumberLabel(rack, channel);
        checkNameLabel(rack, document, channel);
        checkTag(rack, channel, channel == 5 ? "SYN" : "SMP");
    }

    CHECK(rack.channelName(0).getText() == "Channel 1");
    CHECK(rack.channelName(5).getText() == "Bass");
    checkLabelColumnOrder(rack);
    checkTagOutline(rack);
}

TEST_CASE("every_fourth_step_number_is_bold")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    for (int step = 0; step < stepCount; ++step)
    {
        checkStepNumberStyle(rack, step);
        checkStepNumberIsInTheHeader(rack, step);
        checkStepNumberIsOverTheColumn(rack, step);
    }
}

TEST_CASE("rack_shows_its_title")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    const auto& title = rack.title();
    CHECK(title.getText() == "Channel rack");
    CHECK(title.getComponentID() == "rackTitle");
    CHECK(rack.findChildWithID("rackTitle") == &title);
    CHECK(title.isVisible());
    checkFont(title.getFont(), beatrix::BeatrixLookAndFeel::uiFontName, 14.0F, true);
    CHECK(title.findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(title.getJustificationType() == juce::Justification::centredLeft);
    CHECK(title.getBorderSize() == juce::BorderSize<int>{});
    // The upper half of the header above the label column, on one line with the pattern label; the step numbers and
    // the cells keep their places.
    CHECK(title.getBounds() == juce::Rectangle<int>(sidePadding, 0, labelColumnWidth, headerHeight / 2));
    CHECK(title.getBounds().getCentreY() == rack.patternLabel().getBounds().getCentreY());
}

void checkPatternLabelStyle(beatrix::ChannelRack& rack)
{
    const auto& label = rack.patternLabel();
    CHECK(label.getComponentID() == "patternLabel");
    CHECK(rack.findChildWithID("patternLabel") == &label);
    CHECK(label.isVisible());
    checkFont(label.getFont(), beatrix::BeatrixLookAndFeel::monoFontName, 11.0F, false);
    CHECK(label.findColour(juce::Label::textColourId) == beatrix::colours::muted);
    CHECK(label.getJustificationType() == juce::Justification::centredRight);
    CHECK(label.getBorderSize() == juce::BorderSize<int>{});
}

// The upper half of the header over the steps, ending where the last cell ends; the step numbers sit below it.
void checkPatternLabelIsAboveTheStepNumbers(beatrix::ChannelRack& rack)
{
    const auto right = rack.getWidth() - sidePadding;
    CHECK(rack.patternLabel().getBounds() == juce::Rectangle<int>(firstCellX, 0, right - firstCellX, headerHeight / 2));
    for (int step = 0; step < stepCount; ++step)
    {
        INFO("step " << step);
        const auto& number = stepNumberLabelOf(rack, step);
        CHECK(number.getBounds() ==
              juce::Rectangle<int>(number.getX(), headerHeight / 2, number.getWidth(), headerHeight / 2));
    }
}

TEST_CASE("pattern_label_shows_the_channel_count")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    CHECK(rack.patternLabel().getText() == patternText(channelCount));
    checkPatternLabelStyle(rack);
    checkPatternLabelIsAboveTheStepNumbers(rack);
}

void removeChannelFrom(beatrix::ProjectDocument& document, int channel)
{
    document.modify([channel](beatrix::Project& project) { REQUIRE(project.removeChannel(channel)); });
}

void addChannelTo(beatrix::ProjectDocument& document)
{
    document.modify([](beatrix::Project& project) { REQUIRE(project.addChannel()); });
}

beatrix::Project projectWithOneChannel()
{
    beatrix::Project project;
    while (project.channelCount() > 1)
    {
        REQUIRE(project.removeChannel(0));
    }
    return project;
}

TEST_CASE("pattern_label_follows_channel_count_changes")
{
    RackFixture fixture;
    auto& document = fixture.document;
    const auto& label = fixture.rack.patternLabel();

    removeChannelFrom(document, 2);
    CHECK(label.getText() == patternText(channelCount - 1));

    removeChannelFrom(document, 0);
    CHECK(label.getText() == patternText(channelCount - 2));

    addChannelTo(document);
    CHECK(label.getText() == patternText(channelCount - 1));

    // A replaced project, as when a file is opened, shows its own count.
    document.replace(projectWithOneChannel());
    CHECK(label.getText() == patternText(1));
}

void checkCellMatchesColumn(const juce::Component& cell, const Column& column)
{
    CHECK(cell.getX() == column.left);
    CHECK(cell.getWidth() == column.width);
}

void checkCellGap(const std::vector<juce::Component*>& cells, std::size_t step)
{
    if (step == 0)
    {
        return;
    }

    CHECK(cells.at(step)->getX() - cells.at(step - 1)->getRight() == gapBefore(static_cast<int>(step)));
}

void checkRowFillsTheWidth(beatrix::ChannelRack& rack, int channel, const std::array<Column, stepCount>& columns,
                           int rackWidth)
{
    const auto cells = cellsOf(rack, channel);
    int narrowest = cells.front()->getWidth();
    int widest = 0;
    for (std::size_t step = 0; step < cells.size(); ++step)
    {
        INFO("channel " << channel << ", step " << step);
        const auto& cell = *cells.at(step);
        checkCellMatchesColumn(cell, columns.at(step));
        CHECK(rack.getLocalBounds().contains(inRack(rack, cell)));
        checkCellGap(cells, step);
        narrowest = std::min(narrowest, cell.getWidth());
        widest = std::max(widest, cell.getWidth());
    }
    CHECK(widest - narrowest <= 1);
    CHECK(cells.back()->getRight() == rackWidth - sidePadding);
}

TEST_CASE("grid_fills_the_width_at_any_rack_width")
{
    RackFixture fixture;
    auto& rack = fixture.rack;

    for (const int width : rackWidths)
    {
        INFO("rack width " << width);
        rack.setSize(width, rackHeight);

        const auto columns = expectedColumns(width);
        for (int channel = 0; channel < channelCount; ++channel)
        {
            checkRowFillsTheWidth(rack, channel, columns, width);
        }
    }
}

void checkStepNumberMatchesColumn(beatrix::ChannelRack& rack, int step, const Column& column)
{
    auto& label = stepNumberLabelOf(rack, step);
    const auto& cell = cellAt(rack, 0, step);
    CHECK(label.getX() == column.left);
    CHECK(label.getWidth() == column.width);
    CHECK(label.getX() == cell.getX());
    CHECK(label.getWidth() == cell.getWidth());
    CHECK(label.getBottom() <= inRack(rack, cell).getY());
}

void checkStepNumbersOverColumns(beatrix::ChannelRack& rack, const std::array<Column, stepCount>& columns)
{
    for (int step = 0; step < stepCount; ++step)
    {
        INFO("step " << step);
        checkStepNumberMatchesColumn(rack, step, columns.at(static_cast<std::size_t>(step)));
    }
}

TEST_CASE("step_numbers_stay_over_their_columns_at_any_rack_width")
{
    RackFixture fixture;
    auto& rack = fixture.rack;

    for (const int width : rackWidths)
    {
        INFO("rack width " << width);
        rack.setSize(width, rackHeight);
        checkStepNumbersOverColumns(rack, expectedColumns(width));
    }
}

TEST_CASE("no_room_below_the_header_leaves_the_cells_unchanged")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    std::vector<juce::Rectangle<int>> before;
    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            before.push_back(cellAt(rack, channel, step).getBounds());
        }
    }

    // The header alone leaves no height for a row, so the layout must not shrink the cells to nothing.
    rack.setSize(beatrix::MainComponent::minimumWidth, headerHeight);

    std::size_t index = 0;
    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            INFO("channel " << channel << ", step " << step);
            auto& cell = cellAt(rack, channel, step);
            CHECK(cell.getBounds() == before.at(index));
            CHECK(cell.getHeight() > 0);
            ++index;
        }
    }
}

TEST_CASE("clicking_a_cell_toggles_the_step_in_the_model")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& document = fixture.document;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
    ChangeCounter counter;
    document.addListener(&counter);

    auto& cell = dynamic_cast<beatrix::StepCell&>(rack.stepCell(2, 1));
    auto& button = buttonOf(cell);

    CHECK_FALSE(cell.isStepOn());
    CHECK_FALSE(button.getClickingTogglesState());
    clickAt(rack, inRack(rack, cell).getCentre());

    CHECK(document.project().channel(2).pattern().isStepOn(1));
    CHECK(counter.changes == 1); // one write per click, and the repaint does not write back
    CHECK(cell.isStepOn());
    CHECK(stepsOnIn(document.project(), 2) == 1); // no other step of this channel changed
    checkOtherChannelsAreOff(document.project(), 2);
    CHECK(centrePixelOf(cell) == beatrix::colours::accent); // an active step is pink

    clickAt(rack, inRack(rack, cell).getCentre());

    CHECK_FALSE(document.project().channel(2).pattern().isStepOn(1));
    CHECK(counter.changes == 2);
    CHECK_FALSE(cell.isStepOn());
    CHECK(centrePixelOf(cell) == beatrix::colours::line); // step 2 is in the first group of four

    checkInactiveShading(rack, 2);

    document.removeListener(&counter);
}

TEST_CASE("mouse_click_at_a_cell_position_toggles_the_step")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& document = fixture.document;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    auto& cell = dynamic_cast<beatrix::StepCell&>(rack.stepCell(4, 7));
    REQUIRE(componentAt(rack, inRack(rack, cell).getCentre()) == &cell);

    clickAt(rack, inRack(rack, cell).getCentre());

    CHECK(document.project().channel(4).pattern().isStepOn(7));
    CHECK(cell.isStepOn());
    CHECK(stepsOnIn(document.project(), 4) == 1);

    clickAt(rack, inRack(rack, cell).getCentre());

    CHECK_FALSE(document.project().channel(4).pattern().isStepOn(7));
    CHECK_FALSE(cell.isStepOn());
}

TEST_CASE("disabled_cell_ignores_a_mouse_click")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& document = fixture.document;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
    ChangeCounter counter;
    document.addListener(&counter);

    auto& cell = dynamic_cast<beatrix::StepCell&>(rack.stepCell(3, 2));
    cell.setEnabled(false);
    REQUIRE(componentAt(rack, inRack(rack, cell).getCentre()) == &cell); // the click really reaches the disabled cell
    clickAt(rack, inRack(rack, cell).getCentre());

    CHECK_FALSE(document.project().channel(3).pattern().isStepOn(2));
    CHECK(counter.changes == 0);
    CHECK_FALSE(cell.isStepOn());

    document.removeListener(&counter);
}

TEST_CASE("set_step_on_requests_a_repaint_only_when_the_state_changes")
{
    int repaints = 0; // before the cell, so the counter outlives the cached image that points at it
    beatrix::StepCell cell(0);
    cell.setSize(cellWidth, cellHeight);
    cell.setVisible(true); // a component repaints only while it is visible
    countRepaints(cell, repaints);

    cell.setStepOn(true);
    CHECK(repaints == 1);

    cell.setStepOn(true); // no change, no repaint
    CHECK(repaints == 1);

    cell.setStepOn(false);
    CHECK(repaints == 2);

    cell.setStepOn(false);
    CHECK(repaints == 2);
}

TEST_CASE("model_change_invalidates_only_the_changed_cells")
{
    std::array<int, stepCount> repaints{}; // before the rack, so the counters outlive the cached images
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& document = fixture.document;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    for (int step = 0; step < stepCount; ++step)
    {
        countRepaints(cellAt(rack, 3, step), repaints.at(static_cast<std::size_t>(step)));
    }

    document.modify([](beatrix::Project& project) { project.channel(3).pattern().setStep(5, true); });

    for (int step = 0; step < stepCount; ++step)
    {
        INFO("step " << step);
        CHECK(repaints.at(static_cast<std::size_t>(step)) == (step == 5 ? 1 : 0));
    }
}

void checkCellIdentity(beatrix::ChannelRack& rack, int channel, int step, std::vector<juce::String>& titles)
{
    auto& cell = dynamic_cast<beatrix::StepCell&>(cellAt(rack, channel, step));
    INFO("channel " << channel << ", step " << step);
    CHECK(cell.isToggleable());
    CHECK_FALSE(cell.getToggleState());
    CHECK_FALSE(cell.isStepOn());
    CHECK(cell.getTitle() == "Channel " + juce::String(channel + 1) + " step " + juce::String(step + 1));
    titles.push_back(cell.getTitle());
}

// Every cell is identifiable on its own, so a screen reader never announces two identical buttons.
void checkTitlesAreUnique(const std::vector<juce::String>& titles)
{
    for (std::size_t first = 0; first < titles.size(); ++first)
    {
        for (std::size_t second = first + 1; second < titles.size(); ++second)
        {
            INFO("titles " << first << " and " << second);
            CHECK(titles.at(first) != titles.at(second));
        }
    }
}

TEST_CASE("step_cell_is_toggleable_and_has_a_unique_title")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    std::vector<juce::String> titles;
    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            checkCellIdentity(rack, channel, step, titles);
        }
    }
    checkTitlesAreUnique(titles);

    auto& cell = dynamic_cast<beatrix::StepCell&>(cellAt(rack, 1, 4));
    cell.setStepOn(true);
    CHECK(cell.getToggleState());
    CHECK(cell.isStepOn());

    cell.setStepOn(false);
    CHECK_FALSE(cell.getToggleState());
    CHECK_FALSE(cell.isStepOn());
}

TEST_CASE("step_cell_does_not_take_keyboard_focus")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    for (int step = 0; step < stepCount; ++step)
    {
        INFO("step " << step);
        auto& cell = dynamic_cast<beatrix::StepCell&>(cellAt(rack, 0, step));
        CHECK_FALSE(cell.getWantsKeyboardFocus());
    }
}

// The colour a cell paints from its two flags, without a window.
juce::Colour cellColour(bool on, bool playing)
{
    if (on)
    {
        return playing ? beatrix::colours::accentPlaying : beatrix::colours::accent;
    }
    return playing ? beatrix::colours::linePlaying : beatrix::colours::line;
}

void checkBrightness(beatrix::StepCell& cell, bool on, bool playing = false)
{
    cell.setStepOn(on);
    cell.setPlayhead(playing);

    const auto background = cellColour(on, playing);
    const auto brighter = background.brighter(0.1F);
    CHECK(paintedCentre(cell, false, false) == background);
    CHECK(paintedCentre(cell, true, false) == brighter);
    CHECK(paintedCentre(cell, false, true) == brighter);
    CHECK(paintedCentre(cell, true, true) == brighter);
}

TEST_CASE("highlighted_or_pressed_cell_is_brighter")
{
    beatrix::StepCell cell(0);
    cell.setSize(cellWidth, cellHeight);

    checkBrightness(cell, false);
    checkBrightness(cell, true);
}

TEST_CASE("playing_cell_is_brighter_on_hover")
{
    beatrix::StepCell cell(0);
    cell.setSize(cellWidth, cellHeight);

    // Inside the playing column an on step is the bright accent and an off step the warm line,
    // both 10% brighter while hovered or pressed.
    checkBrightness(cell, true, true);
    checkBrightness(cell, false, true);
    CHECK(cell.isPlayhead());

    // Leaving the playing column drops the cell back to its base colour.
    cell.setPlayhead(false);
    CHECK_FALSE(cell.isPlayhead());
    CHECK(paintedCentre(cell, false, false) == beatrix::colours::line);
}

int opaquePixels(const juce::Image& image, juce::Rectangle<int> area)
{
    int painted = 0;
    for (int y = area.getY(); y < area.getBottom(); ++y)
    {
        for (int x = area.getX(); x < area.getRight(); ++x)
        {
            if (image.getPixelAt(x, y).getAlpha() > 0)
            {
                ++painted;
            }
        }
    }
    return painted;
}

int changedPixels(const juce::Image& before, const juce::Image& after, juce::Rectangle<int> area)
{
    int changed = 0;
    for (int y = area.getY(); y < area.getBottom(); ++y)
    {
        for (int x = area.getX(); x < area.getRight(); ++x)
        {
            if (before.getPixelAt(x, y) != after.getPixelAt(x, y))
            {
                ++changed;
            }
        }
    }
    return changed;
}

TEST_CASE("instrument_tag_paints_its_text")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    auto& tag = tagOf(rack, 0);

    // The outline sits on the edge, so the glyphs are the only opaque pixels well inside it.
    const auto inner = tag.getLocalBounds().reduced(3);
    const auto image = tag.createComponentSnapshot(tag.getLocalBounds(), false, 1.0F);
    CHECK(opaquePixels(image, inner) > 0);

    // The glyphs use the button's text colour, so changing that colour changes the painted pixels.
    tag.setColour(juce::TextButton::textColourOffId, juce::Colours::red);
    const auto recoloured = tag.createComponentSnapshot(tag.getLocalBounds(), false, 1.0F);
    CHECK(changedPixels(image, recoloured, inner) > 0);
}

TEST_CASE("model_change_refreshes_channel_one_and_step_one")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& document = fixture.document;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    document.modify([](beatrix::Project& project) { project.channel(0).pattern().setStep(0, true); });

    auto& cell = dynamic_cast<beatrix::StepCell&>(cellAt(rack, 0, 0));
    CHECK(cell.isStepOn());
    CHECK(centrePixelOf(cell) == beatrix::colours::accent);
    CHECK(stepsOnIn(document.project(), 0) == 1);
}

TEST_CASE("model_change_repaints_the_grid")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& document = fixture.document;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
    ChangeCounter counter;
    document.addListener(&counter);

    document.modify(
        [](beatrix::Project& project)
        {
            project.channel(1).pattern().setStep(3, true);
            project.channel(5).pattern().setStep(9, true);
            project.channel(3).setName("Clap");
            project.channel(2).setInstrument(beatrix::InstrumentType::synth);
        });

    CHECK(counter.changes == 1); // the refresh does not write back
    checkChangedStepsShowTheModel(rack, document);
    checkChangedLabelsShowTheModel(rack);

    // Removing a channel rebuilds the rows and lays the grid out again.
    document.modify([](beatrix::Project& project) { static_cast<void>(project.removeChannel(7)); });

    CHECK(counter.changes == 2);
    checkRowsWereRebuilt(rack, document);
    checkAllCellsInside(rack, channelCount - 1);

    // With 7 rows the row height grows to 33 px, so the second row starts at 44 + 33 + 8.
    CHECK(inRack(rack, cellAt(rack, 1, 0)).getY() == 85);
    CHECK(cellAt(rack, 1, 0).getHeight() == 17);

    document.removeListener(&counter);
}

TEST_CASE("playing_step_column_is_highlighted")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& transport = fixture.transport;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
    fixture.document.modify([](beatrix::Project& project) { project.channel(1).pattern().setStep(6, true); });

    transport.step = 6;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 6; }));

    // Step 7 of every channel: the bright accent for an on step, the warm line for an off step.
    checkColumnIsHighlighted(rack, 6, channelCount);

    // The other columns keep their colours, including the alternation of the groups of four.
    CHECK(centrePixelOf(cellAt(rack, 0, 5)) == beatrix::colours::panel);
    CHECK(centrePixelOf(cellAt(rack, 0, 8)) == beatrix::colours::line);
    CHECK(centrePixelOf(cellAt(rack, 1, 5)) == beatrix::colours::panel);
}

TEST_CASE("highlight_follows_the_playhead")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& transport = fixture.transport;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
    fixture.document.modify([](beatrix::Project& project) { project.channel(0).pattern().setStep(3, true); });

    transport.step = 3;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 3; }));
    checkColumnIsHighlighted(rack, 3, channelCount);
    CHECK(centrePixelOf(cellAt(rack, 0, 3)) == beatrix::colours::accentPlaying);

    transport.step = 11;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 11; }));

    checkColumnIsHighlighted(rack, 11, channelCount);
    // The column the playhead left is back to its base colours, the on step pink again.
    checkColumnIsNotHighlighted(rack, 3, channelCount);
    CHECK(centrePixelOf(cellAt(rack, 0, 3)) == beatrix::colours::accent);
    // Neighbours on both sides of the groups of four keep the alternation.
    CHECK(centrePixelOf(cellAt(rack, 0, 2)) == beatrix::colours::line);
    CHECK(centrePixelOf(cellAt(rack, 0, 4)) == beatrix::colours::panel);
    CHECK(centrePixelOf(cellAt(rack, 0, 12)) == beatrix::colours::panel);
}

TEST_CASE("highlight_wraps_to_the_first_step")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& transport = fixture.transport;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
    fixture.document.modify([](beatrix::Project& project) { project.channel(2).pattern().setStep(0, true); });

    // The last step is highlighted first, so the wrap has a column to leave.
    transport.step = 11;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 11; }));

    transport.step = 0;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 0; }));

    // The first column is highlighted, with the accent on the active step of channel 3.
    checkColumnIsHighlighted(rack, 0, channelCount);
    CHECK(centrePixelOf(cellAt(rack, 2, 0)) == beatrix::colours::accentPlaying);
    // The last column is back to its base colours.
    checkColumnIsNotHighlighted(rack, 11, channelCount);
    CHECK(centrePixelOf(cellAt(rack, 0, 11)) == beatrix::colours::line);
}

TEST_CASE("highlight_disappears_on_stop")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& transport = fixture.transport;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    transport.step = 5;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 5; }));
    checkColumnIsHighlighted(rack, 5, channelCount);

    transport.stop(); // the transport reports step -1
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == -1; }));

    checkNoColumnIsHighlighted(rack, channelCount);
    checkInactiveShading(rack, 0);
}

TEST_CASE("highlight_repaints_only_the_changing_columns")
{
    // Before the rack, so the counters outlive the cached images that point at them.
    std::array<std::array<int, stepCount>, channelCount> repaints{};
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& transport = fixture.transport;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    transport.step = 3;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 3; }));

    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            countRepaints(cellAt(rack, channel, step),
                          repaints.at(static_cast<std::size_t>(channel)).at(static_cast<std::size_t>(step)));
        }
    }

    transport.step = 4;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 4; }));

    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            INFO("channel " << channel << ", step " << step);
            const bool changedColumn = step == 3 || step == 4;
            CHECK(repaints.at(static_cast<std::size_t>(channel)).at(static_cast<std::size_t>(step)) ==
                  (changedColumn ? 1 : 0));
        }
    }

    // A tick that finds the same step repaints nothing at all.
    for (auto& row : repaints)
    {
        row.fill(0);
    }
    // The waitForTimer above already consumed the tick it was waiting for, so wait until another one is due
    // (30 Hz) and pump that one: the early return in ChannelRack::refreshPlayhead has to see the same step.
    juce::Thread::sleep(50);
    juce::Timer::callPendingTimersSynchronously();
    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            INFO("channel " << channel << ", step " << step);
            CHECK(repaints.at(static_cast<std::size_t>(channel)).at(static_cast<std::size_t>(step)) == 0);
        }
    }
}

TEST_CASE("rack_reflects_the_playhead_before_the_first_timer_tick")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    transport.step = 2;
    beatrix::ChannelRack rack(document, transport); // no timer tick before the checks below
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    CHECK(rack.highlightedStep() == 2);
    checkColumnIsHighlighted(rack, 2, channelCount);
    checkColumnIsNotHighlighted(rack, 3, channelCount);
}

TEST_CASE("out_of_range_playhead_highlights_nothing")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& transport = fixture.transport;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    for (const int step : {-2, 16, 99})
    {
        INFO("playhead step " << step);
        transport.step = 5;
        REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 5; })); // a column is highlighted first

        transport.step = step;
        REQUIRE(waitForTimer([&] { return rack.highlightedStep() == -1; }));

        checkNoColumnIsHighlighted(rack, channelCount);
    }
}

TEST_CASE("highlight_survives_a_channel_count_change")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    auto& transport = fixture.transport;
    auto& document = fixture.document;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    transport.step = 9;
    REQUIRE(waitForTimer([&] { return rack.highlightedStep() == 9; }));

    document.modify([](beatrix::Project& project) { static_cast<void>(project.removeChannel(7)); });

    // The rows are rebuilt without an extra component for the highlight.
    REQUIRE(document.project().channelCount() == channelCount - 1);
    CHECK(rack.getNumChildComponents() == rackComponents);
    CHECK(rowsContentOf(rack).getNumChildComponents() == ((channelCount - 1) * componentsPerRow) + 1);
    CHECK(rack.highlightedStep() == 9);
    checkColumnIsHighlighted(rack, 9, channelCount - 1);
    checkColumnIsNotHighlighted(rack, 8, channelCount - 1);
}

TEST_CASE("clicking_an_instrument_tag_reports_its_channel")
{
    RackFixture fixture;
    std::vector<int> clicked;
    fixture.rack.setInstrumentTagHandler([&clicked](int channel) { clicked.push_back(channel); });

    tagOf(fixture.rack, 3).onClick();
    // Rebuilt rows report their channel too.
    fixture.document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(0)); });
    tagOf(fixture.rack, 0).onClick();

    CHECK(clicked == std::vector<int>{3, 0});
}

TEST_CASE("clicking_an_instrument_tag_without_a_handler_does_nothing")
{
    RackFixture fixture;

    tagOf(fixture.rack, 1).onClick();

    CHECK(fixture.document.project() == beatrix::ProjectDocument{}.project());
}

TEST_CASE("instrument_tags_have_an_accessible_title")
{
    RackFixture fixture;

    CHECK(tagOf(fixture.rack, 0).getTitle() == "Channel 1 instrument");
    CHECK(tagOf(fixture.rack, 3).getTitle() == "Channel 4 instrument");
}
