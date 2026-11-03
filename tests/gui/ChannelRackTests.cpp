#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/StepCell.h>
#include <beatrix/model/InstrumentParams.h>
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
constexpr int groupSize = 4;
constexpr int gap = 4;
constexpr int groupGap = 10;
constexpr int headerHeight = 44;
constexpr int firstCellY = 52;
constexpr int rowHeight = 32;
constexpr int cellHeight = 16;
// One row holds a number label, a name label, an instrument tag and 16 cells; the rack adds 16 step numbers.
constexpr int componentsPerRow = 3 + stepCount;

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

juce::Label& numberLabelOf(beatrix::ChannelRack& rack, int channel)
{
    auto* label = dynamic_cast<juce::Label*>(rack.findChildWithID("channelNumber" + juce::String(channel)));
    REQUIRE(label != nullptr);
    return *label;
}

juce::Button& tagOf(beatrix::ChannelRack& rack, int channel)
{
    auto* tag = dynamic_cast<juce::Button*>(&rack.instrumentTag(channel));
    REQUIRE(tag != nullptr);
    return *tag;
}

void checkFont(const juce::Font& font, const juce::String& typeface, float height, bool bold)
{
    CHECK(font.getTypefaceName() == typeface);
    CHECK(font.getHeight() == height);
    CHECK(font.isBold() == bold);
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

TEST_CASE("row_shows_number_name_and_instrument_tag")
{
    beatrix::ProjectDocument document;
    document.modify(
        [](beatrix::Project& project)
        {
            project.channel(5).setName("Bass");
            project.channel(5).setInstrument(beatrix::InstrumentType::synth);
        });

    beatrix::ChannelRack rack(document);
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    for (int channel = 0; channel < channelCount; ++channel)
    {
        INFO("channel " << channel);
        const auto& name = document.project().channel(channel).name();

        auto& number = numberLabelOf(rack, channel);
        CHECK(number.getText() == juce::String(channel + 1).paddedLeft('0', 2));
        checkFont(number.getFont(), beatrix::BeatrixLookAndFeel::monoFontName, 11.0F, false);
        CHECK(number.findColour(juce::Label::textColourId) == beatrix::colours::muted);

        auto& channelName = rack.channelName(channel);
        CHECK(channelName.getText() == name);
        checkFont(channelName.getFont(), beatrix::BeatrixLookAndFeel::uiFontName, 15.0F, false);
        CHECK(channelName.findColour(juce::Label::textColourId) == beatrix::colours::cream);

        auto& tag = tagOf(rack, channel);
        CHECK(tag.getButtonText() == (channel == 5 ? "SYN" : "SMP"));
        CHECK(tag.findColour(juce::TextButton::textColourOffId) == beatrix::colours::muted);
        CHECK(tag.isVisible());
        CHECK(rack.isParentOf(&tag));
        CHECK(rack.getLocalBounds().contains(tag.getBounds()));
    }

    CHECK(rack.channelName(0).getText() == "Channel 1");
    CHECK(rack.channelName(5).getText() == "Bass");

    // Number, name and tag sit in the label column, in that order, left of the first cell.
    auto& number = numberLabelOf(rack, 0);
    auto& channelName = rack.channelName(0);
    auto& tag = tagOf(rack, 0);
    CHECK(number.getX() < channelName.getX());
    CHECK(channelName.getRight() <= tag.getX());
    CHECK(tag.getRight() <= rack.stepCell(0, 0).getX());
    CHECK(number.getY() == channelName.getY());
    CHECK(tag.getY() + (tag.getHeight() / 2) == number.getY() + (number.getHeight() / 2));

    // The tag is an outlined rounded box.
    const auto tagImage = tag.createComponentSnapshot(tag.getLocalBounds(), false, 1.0F);
    CHECK(tagImage.getPixelAt(0, tag.getHeight() / 2) == beatrix::colours::line);
    CHECK(tagImage.getPixelAt(tag.getWidth() / 2, 0) == beatrix::colours::line);
    CHECK(tagImage.getPixelAt(0, 0).getAlpha() == 0); // the corner is rounded
}

TEST_CASE("every_fourth_step_number_is_bold")
{
    RackFixture fixture;
    auto& rack = fixture.rack;
    rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);

    for (int step = 0; step < stepCount; ++step)
    {
        INFO("step " << step);
        auto* label = dynamic_cast<juce::Label*>(rack.findChildWithID("stepNumber" + juce::String(step)));
        REQUIRE(label != nullptr);

        const bool everyFourth = (step % 4) == 0;
        CHECK(label->getText() == juce::String(step + 1));
        checkFont(label->getFont(), beatrix::BeatrixLookAndFeel::monoFontName, 10.0F, everyFourth);
        CHECK(label->findColour(juce::Label::textColourId) ==
              (everyFourth ? beatrix::colours::cream : beatrix::colours::muted));
        CHECK(label->isVisible());
        CHECK(rack.isParentOf(label));
        CHECK(rack.getLocalBounds().contains(label->getBounds()));

        // The number sits above its column.
        const auto& cell = rack.stepCell(0, step);
        CHECK(label->getX() == cell.getX());
        CHECK(label->getWidth() == cell.getWidth());
        CHECK(label->getBottom() <= cell.getY());
    }
}

namespace
{
struct ChangeCounter final : beatrix::ProjectDocument::Listener
{
    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++changes;
    }

    int changes = 0;
};

juce::Button& buttonOf(juce::Component& cell)
{
    auto* button = dynamic_cast<juce::Button*>(&cell);
    REQUIRE(button != nullptr);
    return *button;
}

juce::Colour centrePixelOf(juce::Component& component)
{
    const auto image = component.createComponentSnapshot(component.getLocalBounds(), false, 1.0F);
    return image.getPixelAt(component.getWidth() / 2, component.getHeight() / 2);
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
} // namespace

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
    button.onClick();

    CHECK(document.project().channel(2).pattern().isStepOn(1));
    CHECK(counter.changes == 1); // one write per click, and the repaint does not write back
    CHECK(cell.isStepOn());
    CHECK(stepsOnIn(document.project(), 2) == 1); // no other step of this channel changed
    for (int channel = 0; channel < channelCount; ++channel)
    {
        if (channel != 2)
        {
            CHECK(stepsOnIn(document.project(), channel) == 0);
        }
    }
    CHECK(centrePixelOf(cell) == beatrix::colours::accent); // an active step is pink

    button.onClick();

    CHECK_FALSE(document.project().channel(2).pattern().isStepOn(1));
    CHECK(counter.changes == 2);
    CHECK_FALSE(cell.isStepOn());
    CHECK(centrePixelOf(cell) == beatrix::colours::line); // step 2 is in the first group of four

    // The inactive shading runs in groups of four: line for 1-4 and 9-12, panel for 5-8 and 13-16.
    CHECK(centrePixelOf(rack.stepCell(2, 4)) == beatrix::colours::panel);
    CHECK(centrePixelOf(rack.stepCell(2, 8)) == beatrix::colours::line);
    CHECK(centrePixelOf(rack.stepCell(2, 12)) == beatrix::colours::panel);

    document.removeListener(&counter);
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
    CHECK(dynamic_cast<beatrix::StepCell&>(rack.stepCell(1, 3)).isStepOn());
    CHECK_FALSE(dynamic_cast<beatrix::StepCell&>(rack.stepCell(1, 2)).isStepOn());
    CHECK(dynamic_cast<beatrix::StepCell&>(rack.stepCell(5, 9)).isStepOn());
    CHECK(stepsOnIn(document.project(), 1) == 1);
    CHECK(stepsOnIn(document.project(), 5) == 1);
    CHECK(centrePixelOf(rack.stepCell(1, 3)) == beatrix::colours::accent);
    CHECK(rack.channelName(3).getText() == "Clap");
    CHECK(tagOf(rack, 2).getButtonText() == "SYN");
    CHECK(tagOf(rack, 1).getButtonText() == "SMP");

    // Removing a channel rebuilds the rows and lays the grid out again.
    document.modify([](beatrix::Project& project) { static_cast<void>(project.removeChannel(7)); });

    CHECK(counter.changes == 2);
    REQUIRE(document.project().channelCount() == 7);
    CHECK(rack.getNumChildComponents() == ((channelCount - 1) * componentsPerRow) + stepCount);
    CHECK(rack.channelName(6).getText() == "Channel 7");
    CHECK(dynamic_cast<beatrix::StepCell&>(rack.stepCell(5, 9)).isStepOn()); // the state survives the rebuild
    for (int channel = 0; channel < channelCount - 1; ++channel)
    {
        for (int step = 0; step < stepCount; ++step)
        {
            CHECK(rack.getLocalBounds().contains(rack.stepCell(channel, step).getBounds()));
        }
    }
    // With 7 rows the row height grows to 37 px, so the second row starts at 44 + 37 + 8.
    CHECK(rack.stepCell(1, 0).getY() == 89);
    CHECK(rack.stepCell(1, 0).getHeight() == 21);

    document.removeListener(&counter);
}
