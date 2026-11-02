#pragma once

#include <beatrix/gui/MixerStrip.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace beatrix
{
class MixerView final : public juce::Component
{
public:
    explicit MixerView(ProjectDocument& document);

    int stripCount() const;       // channels + master
    MixerStrip& strip(int index); // channel strips first, master last

    void resized() override;

private:
    std::vector<std::unique_ptr<MixerStrip>> strips_;

    JUCE_LEAK_DETECTOR(MixerView)
};
} // namespace beatrix
