#pragma once

#include <beatrix/gui/StepCell.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>
#include <vector>

namespace beatrix
{
// The step grid: one row per channel and one cell per step of the 16-step pattern.
class ChannelRack final : public juce::Component, private ProjectDocument::Listener
{
public:
    explicit ChannelRack(ProjectDocument& document);
    ~ChannelRack() override;

    ChannelRack(const ChannelRack&) = delete;
    ChannelRack& operator=(const ChannelRack&) = delete;
    ChannelRack(ChannelRack&&) = delete;
    ChannelRack& operator=(ChannelRack&&) = delete;

    juce::Component& stepCell(int channel, int step); // for GUI tests

    void resized() override;

private:
    struct Row
    {
        std::array<std::unique_ptr<StepCell>, stepsPerPattern> cells;
    };

    void projectChanged(const Project& project) override;
    void rebuildRows(const Project& project); // one row per channel, showing the model

    ProjectDocument& document_;
    std::vector<Row> rows_;

    JUCE_LEAK_DETECTOR(ChannelRack)
};
} // namespace beatrix
