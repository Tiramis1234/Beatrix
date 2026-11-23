#pragma once

#include <beatrix/gui/ParameterCard.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>

namespace beatrix
{
// A few cycles of the selected waveform.
class SynthWaveformView final : public juce::Component
{
public:
    void setWaveform(Waveform waveform);
    void paint(juce::Graphics& g) override;

private:
    Waveform waveform_ = Waveform::saw;

    JUCE_LEAK_DETECTOR(SynthWaveformView)
};

// The shape of the amp envelope with its attack, decay, sustain and release.
class EnvelopeView final : public juce::Component
{
public:
    void setParams(const SynthParams& params);
    void paint(juce::Graphics& g) override;

private:
    SynthParams params_;

    JUCE_LEAK_DETECTOR(EnvelopeView)
};

// The synth view of the instrument editor (mockup: docs/ui/synth-editor.png): the waveform, the note, Preview, the
// waveform and envelope shapes, attack, decay, sustain, release, cutoff, resonance and gain. It writes the channel's
// SynthParams through the document; InstrumentEditor calls refresh() with the channel whenever the project changes.
class SynthEditor final : public juce::Component
{
public:
    SynthEditor(ProjectDocument& document, int channelIndex, Transport& preview);

    void refresh(const Channel& channel); // shows the channel without writing back

    void resized() override;

private:
    void edit(const std::function<void(SynthParams&)>& change); // writes the changed params through the document

    ProjectDocument& document_;
    int channelIndex_;
    Transport& preview_;

    std::array<juce::TextButton, 4> waveforms_; // in Waveform order
    juce::Label noteCaption_;
    juce::TextButton noteDown_{"-"};
    juce::Label note_;
    juce::TextButton noteUp_{"+"};
    juce::TextButton previewButton_{"Preview"};
    SynthWaveformView waveformView_;
    EnvelopeView envelopeView_;
    juce::Label envelopeCaption_;
    juce::Label filterCaption_;
    ParameterCard attack_;
    ParameterCard decay_;
    ParameterCard sustain_;
    ParameterCard release_;
    ParameterCard cutoff_;
    ParameterCard resonance_;
    ParameterCard gain_;

    JUCE_LEAK_DETECTOR(SynthEditor)
};
} // namespace beatrix
