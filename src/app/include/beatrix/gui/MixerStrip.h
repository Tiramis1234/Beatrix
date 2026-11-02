#pragma once

#include <beatrix/model/Project.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
// One mixer channel: name, pan, mute, solo and a volume fader. The master strip has only the name and the fader.
class MixerStrip final : public juce::Component
{
public:
    static constexpr int masterIndex = -1;

    explicit MixerStrip(int channelIndex); // channelIndex or masterIndex

    juce::Slider& volumeFader();
    juce::Slider& panControl();
    juce::Button& muteButton(); // hidden on the master
    juce::Button& soloButton(); // hidden on the master

    void refresh(const Project& project); // shows the strip's track; does not touch the model

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    [[nodiscard]] bool isMaster() const;

    int channelIndex_;
    juce::Label name_;
    juce::Slider pan_;
    juce::TextButton mute_{"M"};
    juce::TextButton solo_{"S"};
    juce::Slider fader_;

    JUCE_LEAK_DETECTOR(MixerStrip)
};
} // namespace beatrix
