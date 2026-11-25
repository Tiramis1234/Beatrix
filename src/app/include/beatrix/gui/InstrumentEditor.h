#pragma once

#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/gui/SynthEditor.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
// Edits the sound of one channel: a header with the channel's name and a Sampler / Synth switch, above the sampler
// or the synth view. Switching keeps the settings of the other instrument. Preview plays the channel through the
// transport. Message thread only.
class InstrumentEditor final : public juce::Component, private ProjectDocument::Listener
{
public:
    InstrumentEditor(ProjectDocument& document, int channelIndex, Transport& preview);
    ~InstrumentEditor() override;

    InstrumentEditor(const InstrumentEditor&) = delete;
    InstrumentEditor& operator=(const InstrumentEditor&) = delete;
    InstrumentEditor(InstrumentEditor&&) = delete;
    InstrumentEditor& operator=(InstrumentEditor&&) = delete;

    [[nodiscard]] int channelIndex() const;
    juce::Label& nameLabel();
    juce::Label& hintLabel(); // how the instrument plays
    juce::Button& samplerButton();
    juce::Button& synthButton();
    SamplerEditor& samplerEditor();
    SynthEditor& synthEditor();

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void projectChanged(const Project& project) override;
    void refresh(const Project& project); // shows the channel without writing back
    void setInstrument(InstrumentType type);

    ProjectDocument& document_;
    int channelIndex_;
    juce::Label name_;
    juce::Label hint_;
    juce::TextButton sampler_{"SAMPLER"};
    juce::TextButton synth_{"SYNTH"};
    SamplerEditor samplerEditor_;
    SynthEditor synthEditor_;

    JUCE_LEAK_DETECTOR(InstrumentEditor)
};
} // namespace beatrix
