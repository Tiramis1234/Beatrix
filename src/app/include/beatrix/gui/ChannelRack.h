#pragma once

#include <beatrix/gui/StepCell.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace beatrix
{
// The step grid: one row per channel and one cell per step of the 16-step pattern, and a button under the last row that
// adds a channel. The title and the step numbers stay at the top; the rows and the button scroll in a viewport when
// the rack is too short for the rows at their minimum height. A right click on a channel name opens a menu that clears
// or removes that channel. Dropping one audio file (.wav, .aiff, .aif or .flac) on a row loads it into that channel's
// sampler and names the channel after it.
class ChannelRack final : public juce::Component,
                          public juce::FileDragAndDropTarget,
                          private ProjectDocument::Listener,
                          private juce::Timer
{
public:
    ChannelRack(ProjectDocument& document, Transport& transport);
    ~ChannelRack() override;

    ChannelRack(const ChannelRack&) = delete;
    ChannelRack& operator=(const ChannelRack&) = delete;
    ChannelRack(ChannelRack&&) = delete;
    ChannelRack& operator=(ChannelRack&&) = delete;

    juce::Component& stepCell(int channel, int step); // for GUI tests
    juce::Component& instrumentTag(int channel);      // a click calls the instrument tag handler
    juce::Label& channelName(int channel);            // made editable in #44
    [[nodiscard]] int highlightedStep() const;        // the playing column, or -1
    [[nodiscard]] const juce::Label& title() const;   // component ID "rackTitle"
    // "Pattern 1 · 1/16 · N / 8 channels", N being the channel count; component ID "patternLabel".
    [[nodiscard]] const juce::Label& patternLabel() const;

    // Holds the channel rows and the Add channel button under the fixed title and step numbers; component ID
    // "rackRows". It shows a vertical scrollbar only when the rows at their minimum height do not fit.
    juce::Viewport& rowsViewport();

    // Adds a sampler channel through Project::addChannel; disabled while the project has the most channels.
    juce::Button& addChannelButton();
    // Removes the channel through Project::removeChannel, so the channels after it move up. Ignores an invalid index
    // and the last channel left.
    void removeChannel(int channelIndex);
    // Turns every step of the channel off through Pattern::clear; ignores an invalid index.
    void clearChannelSteps(int channelIndex);
    // The menu of a right click on the channel's name: Clear steps (always enabled), then Remove channel (disabled for
    // the last channel left). Its items do nothing once the rack is gone. For GUI tests, which cannot see the menu
    // window.
    juce::PopupMenu channelMenu(int channel);

    void paint(juce::Graphics& g) override;
    void resized() override;

    // True for exactly one file with a supported audio extension, in any letter case.
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override; // highlights the row under the cursor
    void fileDragMove(const juce::StringArray& files, int x, int y) override;  // moves the highlight with the cursor
    void fileDragExit(const juce::StringArray& files) override;                // clears the highlight
    // Sets the sample path of the channel under the point, switches it to the sampler and names it after the file,
    // without its extension. Ignores files the rack is not interested in and points outside the rows.
    void filesDropped(const juce::StringArray& files, int x, int y) override;
    [[nodiscard]] int dropTargetChannel() const; // -1 when nothing is dragged over a row

    using InstrumentTagHandler = std::function<void(int channel)>;

    // Called with the channel whose SMP / SYN tag was clicked; an empty handler ignores the clicks.
    void setInstrumentTagHandler(InstrumentTagHandler handler);

private:
    struct Row
    {
        std::unique_ptr<juce::Label> number;
        std::unique_ptr<juce::Label> name;
        std::unique_ptr<juce::Button> tag;
        std::array<std::unique_ptr<StepCell>, stepsPerPattern> cells;
    };

    void timerCallback() override;
    void refreshPlayhead(); // highlights the playing column of every row
    void projectChanged(const Project& project) override;
    void rebuildRows(const Project& project);             // one row per channel, showing the model
    void refreshRow(const Project& project, int channel); // shows the channel without writing back
    void toggleStep(int channel, int step);               // writes the click through the document
    void renameChannel(int channel);                      // writes the typed name through the document
    void showChannelMenu(int channel);                    // opens channelMenu(channel) at the channel's name
    void refreshAddButton(const Project& project);        // enabled while a channel can still be added
    [[nodiscard]] int rowHeight() const;                  // 0 until the rack is tall enough to lay out rows
    [[nodiscard]] int contentHeight() const;              // the rows and the footer, never less than the viewport
    [[nodiscard]] int channelAt(int y) const;             // the row at the rack's height y, scrolled, or -1
    void setDropTarget(int channel);                      // repaints when the highlighted row changes

    ProjectDocument& document_;
    Transport& transport_;
    InstrumentTagHandler onInstrumentTag_;
    juce::Label title_;
    juce::Label patternLabel_;
    std::vector<Row> rows_;
    std::array<juce::Label, stepsPerPattern> stepNumbers_;
    juce::TextButton addChannel_{"+ Add channel"};
    juce::Component rowsContent_; // the rows and the button, as tall as the rows need; scrolled by rowsViewport_
    juce::Viewport rowsViewport_;
    int highlightedStep_ = -1;
    int dropTarget_ = -1;

    JUCE_LEAK_DETECTOR(ChannelRack)
};
} // namespace beatrix
