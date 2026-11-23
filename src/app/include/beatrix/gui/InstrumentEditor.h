#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/gui/SynthEditor.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
// Edits the sound of one channel (#43, ADR-0037): a header with the channel name, Sampler | Synth and a short
// description, above the sampler or the synth view of the channel's instrument. Every control writes through the
// document, and the editor follows every project change. Preview plays the channel through the transport. It sizes
// itself for the view it shows; a channel the project no longer has is left as it was, for the window to close.
class InstrumentEditor final : public juce::Component, private ProjectDocument::Listener
{
public:
    static constexpr int editorWidth = 920;
    static constexpr int samplerHeight = 500;
    static constexpr int synthHeight = 600;
    static constexpr int headerHeight = 56; // the header line is drawn just below

    InstrumentEditor(ProjectDocument& document, int channelIndex, Transport& preview);
    ~InstrumentEditor() override;

    InstrumentEditor(const InstrumentEditor&) = delete;
    InstrumentEditor& operator=(const InstrumentEditor&) = delete;
    InstrumentEditor(InstrumentEditor&&) = delete;
    InstrumentEditor& operator=(InstrumentEditor&&) = delete;

    [[nodiscard]] int channelIndex() const;
    // How the sampler view reads and chooses sample files; see SamplerEditor::setSampleSources.
    void setSampleSources(const StreamOpener& open, const SampleChooser& choose);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void projectChanged(const Project& project) override;
    void setInstrument(InstrumentType type); // writes the type through the document

    ProjectDocument& document_;
    int channelIndex_;
    juce::Label name_;
    juce::TextButton samplerType_{"Sampler"};
    juce::TextButton synthType_{"Synth"};
    juce::Label subtitle_;
    SamplerEditor sampler_;
    SynthEditor synth_;

    JUCE_LEAK_DETECTOR(InstrumentEditor)
};
} // namespace beatrix
