#pragma once

#include <beatrix/gui/ParameterCard.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>
#include <vector>

namespace beatrix
{
// Four cycles of the selected waveform (waveformPoints) over a centre line, with "WAVEFORM · SAW" above them.
class SynthWaveformView final : public juce::Component
{
public:
    SynthWaveformView();

    void setWaveform(Waveform waveform);
    [[nodiscard]] juce::Rectangle<float> shapeArea() const; // where the cycles are drawn

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    Waveform waveform_ = Waveform::saw;
    juce::Label caption_;

    JUCE_LEAK_DETECTOR(SynthWaveformView)
};

// The shape of the amp envelope (envelopePoints), filled below its outline, with "AMP ENVELOPE" above it and the
// names A, D, S and R under the middle of their stage.
class EnvelopeView final : public juce::Component
{
public:
    EnvelopeView();

    void setParams(const SynthParams& params);
    [[nodiscard]] juce::Rectangle<float> shapeArea() const; // where the shape is drawn

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void placeStageNames();

    SynthParams params_;
    juce::Label caption_;
    std::array<juce::Label, 4> stageNames_;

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
    template <typename Change>
    void edit(const Change& change); // writes the changed SynthParams through the document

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
    std::vector<std::unique_ptr<ParameterCard>> cards_; // attack, decay, sustain, release, cutoff, resonance, gain

    JUCE_LEAK_DETECTOR(SynthEditor)
};
} // namespace beatrix
