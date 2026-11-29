#pragma once

#include <beatrix/gui/LevelMeter.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace beatrix
{
// One mixer channel: name, pan, mute, solo, a stereo level meter and a volume fader. The master strip has only the
// name, the pink level meter with the clip lamp, and the fader.
class MixerStrip final : public juce::Component
{
public:
    static constexpr int masterIndex = -1;

    MixerStrip(ProjectDocument& document, int channelIndex); // channelIndex or masterIndex

    juce::Slider& volumeFader();
    juce::Slider& panControl();
    juce::Button& muteButton(); // hidden on the master
    juce::Button& soloButton(); // hidden on the master
    LevelMeter& levelMeter();   // the owner feeds it the peaks of the track

    void refresh(const Project& project); // shows the strip's track; does not touch the model

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    [[nodiscard]] bool isMaster() const;
    [[nodiscard]] MixerTrack trackOf(const Project& project) const;
    void edit(const std::function<void(MixerTrack&)>& change); // writes the changed track through the document

    ProjectDocument& document_;
    int channelIndex_;
    juce::Label name_;
    juce::Slider pan_;
    juce::TextButton mute_{"M"};
    juce::TextButton solo_{"S"};
    LevelMeter meter_;
    juce::Slider fader_;

    JUCE_LEAK_DETECTOR(MixerStrip)
};
} // namespace beatrix
