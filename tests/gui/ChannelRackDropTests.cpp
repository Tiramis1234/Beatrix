#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "support/FakeTransport.h"

namespace
{
// The rack is 307 px tall in the main window at its minimum size.
constexpr int rackHeight = 307;
constexpr int channels = 4;

beatrix::Project projectWith(int channelCount)
{
    beatrix::Project project;
    while (project.channelCount() < channelCount)
    {
        project.addChannel();
    }
    while (project.channelCount() > channelCount)
    {
        project.removeChannel(project.channelCount() - 1);
    }
    return project;
}

// A rack over four channels; channel 2 plays the synth and every sampler has a gain, so a drop must keep it.
struct DropFixture
{
    DropFixture() : document(projectWith(channels))
    {
        document.modify(
            [](beatrix::Project& project)
            {
                for (int channel = 0; channel < project.channelCount(); ++channel)
                {
                    project.channel(channel).setName("Channel " + juce::String(channel + 1));
                    project.channel(channel).setSampler({.samplePath = "old.wav", .gainDb = -3.0F});
                }
                project.channel(2).setInstrument(beatrix::InstrumentType::synth);
            });
        rack.setSize(beatrix::MainComponent::minimumWidth, rackHeight);
    }

    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::ChannelRack rack{document, transport};
};

// A path only; the rack never opens the file, so it need not exist.
juce::String samplePath(const juce::String& fileName)
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(fileName).getFullPathName();
}

// A point in the middle of the channel's row, at its first step cell, in the rack's coordinates (the rows sit in the
// rack's viewport).
juce::Point<int> pointOnRow(beatrix::ChannelRack& rack, int channel)
{
    return rack.getLocalArea(&rack.stepCell(channel, 0), rack.stepCell(channel, 0).getLocalBounds()).getCentre();
}

int headerY()
{
    return 5; // above the first row, over the title and the step numbers
}

int footerY(beatrix::ChannelRack& rack)
{
    return rack.getHeight() - 5; // under the last row, by the Add channel button
}

void drop(beatrix::ChannelRack& rack, const juce::StringArray& files, juce::Point<int> at)
{
    rack.fileDragEnter(files, at.x, at.y);
    rack.filesDropped(files, at.x, at.y);
}

// A pixel left of the label column: nothing but the row highlight paints there.
juce::Colour pixelLeftOfRow(beatrix::ChannelRack& rack, int channel)
{
    const auto image = rack.createComponentSnapshot(rack.getLocalBounds(), false, 1.0F);
    return image.getPixelAt(5, pointOnRow(rack, channel).y);
}

void checkDropSetsThePath(const juce::String& fileName)
{
    INFO(fileName);
    DropFixture fixture;
    const auto path = samplePath(fileName);

    REQUIRE(fixture.rack.isInterestedInFileDrag(juce::StringArray(path)));
    drop(fixture.rack, juce::StringArray(path), pointOnRow(fixture.rack, 1));

    const auto& project = fixture.document.project();
    CHECK(project.channel(1).sampler().samplePath == path);
    CHECK(project.channel(1).sampler().gainDb == -3.0F);
    // The other channels keep their samples.
    CHECK(project.channel(0).sampler().samplePath == "old.wav");
    CHECK(project.channel(3).sampler().samplePath == "old.wav");
}

// Entering over row 1 highlights it, then the highlight follows the cursor to the first, the last and row 2.
void checkHighlightFollowsTheCursor(beatrix::ChannelRack& rack, const juce::StringArray& files)
{
    const auto onRow1 = pointOnRow(rack, 1);
    rack.fileDragEnter(files, onRow1.x, onRow1.y);
    CHECK(rack.dropTargetChannel() == 1);
    CHECK(pixelLeftOfRow(rack, 1).getAlpha() > 0);
    CHECK(pixelLeftOfRow(rack, 0).getAlpha() == 0);

    for (const int channel : {0, 3, 2})
    {
        const auto onRow = pointOnRow(rack, channel);
        rack.fileDragMove(files, onRow.x, onRow.y);
        CHECK(rack.dropTargetChannel() == channel);
    }
    CHECK(pixelLeftOfRow(rack, 2).getAlpha() > 0);
    CHECK(pixelLeftOfRow(rack, 1).getAlpha() == 0);
}

void checkNoHighlightOverHeaderOrFooter(beatrix::ChannelRack& rack, const juce::StringArray& files)
{
    const auto x = pointOnRow(rack, 1).x;
    rack.fileDragMove(files, x, headerY());
    CHECK(rack.dropTargetChannel() == -1);
    rack.fileDragMove(files, x, footerY(rack));
    CHECK(rack.dropTargetChannel() == -1);
}

void checkExitAndDropClearTheHighlight(beatrix::ChannelRack& rack, const juce::StringArray& files)
{
    const auto onRow1 = pointOnRow(rack, 1);
    rack.fileDragMove(files, onRow1.x, onRow1.y);
    rack.fileDragExit(files);
    CHECK(rack.dropTargetChannel() == -1);
    CHECK(pixelLeftOfRow(rack, 1).getAlpha() == 0);

    drop(rack, files, onRow1);
    CHECK(rack.dropTargetChannel() == -1);
}
} // namespace

TEST_CASE("dropping_a_wav_sets_the_sample_path")
{
    for (const juce::String fileName : {"kick.wav", "pad.aiff", "hat.aif", "snare.flac", "LOUD.WAV", "Clap.Flac"})
    {
        checkDropSetsThePath(fileName);
    }
}

TEST_CASE("dropping_switches_the_channel_to_sampler")
{
    DropFixture fixture;
    const auto path = samplePath("bass.wav");

    drop(fixture.rack, juce::StringArray(path), pointOnRow(fixture.rack, 2));

    const auto& channel = fixture.document.project().channel(2);
    CHECK(channel.instrument() == beatrix::InstrumentType::sampler);
    CHECK(channel.sampler().samplePath == path);
}

TEST_CASE("dropping_renames_the_channel_to_the_file_name")
{
    DropFixture fixture;

    drop(fixture.rack, juce::StringArray(samplePath("Snare 02.WAV")), pointOnRow(fixture.rack, 3));

    CHECK(fixture.document.project().channel(3).name() == "Snare 02");
    CHECK(fixture.rack.channelName(3).getText() == "Snare 02");
    CHECK(fixture.document.project().channel(0).name() == "Channel 1");
}

TEST_CASE("unsupported_files_are_ignored")
{
    for (const juce::String fileName : {"song.mp3", "notes.txt", "wav", "kick.wav.txt", "kickwav"})
    {
        INFO(fileName);
        DropFixture fixture;
        const auto before = fixture.document.project();
        const juce::StringArray files(samplePath(fileName));

        CHECK_FALSE(fixture.rack.isInterestedInFileDrag(files));
        drop(fixture.rack, files, pointOnRow(fixture.rack, 1));

        CHECK(fixture.document.project() == before);
        CHECK(fixture.rack.dropTargetChannel() == -1);
    }
}

TEST_CASE("several_files_are_ignored")
{
    DropFixture fixture;
    const auto before = fixture.document.project();
    juce::StringArray files;
    files.add(samplePath("kick.wav"));
    files.add(samplePath("snare.wav"));

    CHECK_FALSE(fixture.rack.isInterestedInFileDrag(files));
    CHECK_FALSE(fixture.rack.isInterestedInFileDrag(juce::StringArray()));
    drop(fixture.rack, files, pointOnRow(fixture.rack, 1));
    fixture.rack.filesDropped(juce::StringArray(), pointOnRow(fixture.rack, 1).x, pointOnRow(fixture.rack, 1).y);

    CHECK(fixture.document.project() == before);
    CHECK(fixture.rack.dropTargetChannel() == -1);
}

TEST_CASE("drops_outside_the_rows_are_ignored")
{
    DropFixture fixture;
    auto& rack = fixture.rack;
    const auto before = fixture.document.project();
    const juce::StringArray files(samplePath("kick.wav"));
    const auto x = pointOnRow(rack, 0).x;

    drop(rack, files, {x, headerY()});
    drop(rack, files, {x, footerY(rack)});
    drop(rack, files, {x, -10});
    drop(rack, files, {x, rack.getHeight() + 10});

    CHECK(fixture.document.project() == before);
}

TEST_CASE("row_under_the_drag_is_highlighted")
{
    DropFixture fixture;
    auto& rack = fixture.rack;
    const juce::StringArray files(samplePath("kick.wav"));

    CHECK(rack.dropTargetChannel() == -1);
    CHECK(pixelLeftOfRow(rack, 1).getAlpha() == 0);

    checkHighlightFollowsTheCursor(rack, files);
    checkNoHighlightOverHeaderOrFooter(rack, files);
    checkExitAndDropClearTheHighlight(rack, files);
}

TEST_CASE("the_highlight_is_cleared_when_the_rows_are_rebuilt")
{
    DropFixture fixture;
    auto& rack = fixture.rack;
    const juce::StringArray files(samplePath("kick.wav"));
    const auto onRow3 = pointOnRow(rack, 3);
    rack.fileDragEnter(files, onRow3.x, onRow3.y);
    REQUIRE(rack.dropTargetChannel() == 3);

    fixture.document.modify([](beatrix::Project& project) { project.removeChannel(3); });

    CHECK(rack.dropTargetChannel() == -1);
}

TEST_CASE("a_rejected_file_drag_highlights_no_row")
{
    DropFixture fixture;
    auto& rack = fixture.rack;
    const juce::StringArray files(samplePath("song.mp3"));
    const auto onRow1 = pointOnRow(rack, 1);

    // JUCE only sends these to an interested target, but the rack must not rely on it.
    rack.fileDragEnter(files, onRow1.x, onRow1.y);
    rack.fileDragMove(files, onRow1.x, onRow1.y);

    CHECK(rack.dropTargetChannel() == -1);
}

TEST_CASE("a_rack_without_a_size_takes_no_drop")
{
    DropFixture fixture;
    auto& rack = fixture.rack;
    const auto before = fixture.document.project();
    const juce::StringArray files(samplePath("kick.wav"));
    // Header and footer fill the rack, so it lays out no rows.
    rack.setSize(beatrix::MainComponent::minimumWidth, 72);

    rack.fileDragEnter(files, 10, 60);
    CHECK(rack.dropTargetChannel() == -1);
    rack.filesDropped(files, 10, 60);
    CHECK(fixture.document.project() == before);
}

TEST_CASE("dropping_on_the_first_row_sets_its_sample")
{
    DropFixture fixture;
    const auto path = samplePath("kick.wav");

    drop(fixture.rack, juce::StringArray(path), pointOnRow(fixture.rack, 0));

    CHECK(fixture.document.project().channel(0).sampler().samplePath == path);
    CHECK(fixture.document.project().channel(0).name() == "kick");
}

TEST_CASE("the_first_row_is_highlighted_from_its_top_edge")
{
    DropFixture fixture;
    auto& rack = fixture.rack;
    const juce::StringArray files(samplePath("kick.wav"));
    const auto x = pointOnRow(rack, 0).x;
    const auto top =
        rack.getLocalArea(&rack.channelName(0), rack.channelName(0).getLocalBounds()).getY(); // right under the header

    rack.fileDragEnter(files, x, top - 1);
    CHECK(rack.dropTargetChannel() == -1);
    rack.fileDragMove(files, x, top);
    CHECK(rack.dropTargetChannel() == 0);
    CHECK(pixelLeftOfRow(rack, 0).getAlpha() > 0);
}

TEST_CASE("the_highlight_fills_the_row_in_the_accent_colour")
{
    DropFixture fixture;
    auto& rack = fixture.rack;
    const auto onRow1 = pointOnRow(rack, 1);
    rack.fileDragEnter(juce::StringArray(samplePath("kick.wav")), onRow1.x, onRow1.y);

    const auto image = rack.createComponentSnapshot(rack.getLocalBounds(), false, 1.0F);
    // Both ends of the row, outside the label column and the cells, so only the highlight paints there.
    for (const int x : {5, rack.getWidth() - 5})
    {
        INFO("x " << x);
        const auto pixel = image.getPixelAt(x, onRow1.y);
        CHECK(pixel.getAlpha() > 0);
        // The pink accent: red well above blue, and blue above green.
        CHECK(pixel.getRed() > pixel.getBlue());
        CHECK(pixel.getBlue() > pixel.getGreen());
    }
}
