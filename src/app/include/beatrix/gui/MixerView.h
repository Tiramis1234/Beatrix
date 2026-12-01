#pragma once

#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/gui/MixerStrip.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace beatrix
{
class MixerView final : public juce::Component, private ProjectDocument::Listener, private LevelMonitor::Listener
{
public:
    explicit MixerView(ProjectDocument& document);
    ~MixerView() override;

    MixerView(const MixerView&) = delete;
    MixerView& operator=(const MixerView&) = delete;
    MixerView(MixerView&&) = delete;
    MixerView& operator=(MixerView&&) = delete;

    [[nodiscard]] int stripCount() const;           // channels + master
    MixerStrip& strip(int index);                   // channel strips first, master last
    [[nodiscard]] const juce::Label& title() const; // component ID "mixerTitle"

    // Shows the monitor's peaks in the strip meters, and a click on the master's clip lamp resets the clip there. The
    // monitor must outlive the view. Without one the meters stay empty.
    void setLevelMonitor(LevelMonitor& monitor);

    void resized() override;

private:
    void projectChanged(const Project& project) override;
    void levelsChanged(const Levels& levels) override;
    void rebuildStrips(const Project& project); // one strip per channel plus the master, showing the project

    ProjectDocument& document_;
    LevelMonitor* levelMonitor_ = nullptr;
    juce::Label title_;
    std::vector<std::unique_ptr<MixerStrip>> strips_;

    JUCE_LEAK_DETECTOR(MixerView)
};
} // namespace beatrix
