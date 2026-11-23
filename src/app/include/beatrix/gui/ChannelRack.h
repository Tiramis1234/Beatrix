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
// The step grid: one row per channel and one cell per step of the 16-step pattern.
class ChannelRack final : public juce::Component, private ProjectDocument::Listener, private juce::Timer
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

    // Called with the channel whose SMP / SYN tag was clicked; MainComponent opens its instrument editor (#43).
    void setInstrumentTagHandler(std::function<void(int channel)> handler);

    void resized() override;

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

    ProjectDocument& document_;
    Transport& transport_;
    std::vector<Row> rows_;
    std::array<juce::Label, stepsPerPattern> stepNumbers_;
    int highlightedStep_ = -1;
    std::function<void(int channel)> onInstrumentTag_;

    JUCE_LEAK_DETECTOR(ChannelRack)
};
} // namespace beatrix
