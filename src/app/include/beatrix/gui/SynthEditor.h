#pragma once

#include <beatrix/gui/ParameterCard.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace beatrix
{
// The synth view of the instrument editor: the waveform, the note, Preview, drawings of the waveform and of the amp
// envelope, the envelope (ADSR) and the filter and output gain. Message thread only.
class SynthEditor final : public juce::Component, private ProjectDocument::Listener
{
public:
    enum class Parameter : std::uint8_t
    {
        attack,
        decay,
        sustain,
        release,
        cutoff,
        resonance,
        gain
    };

    SynthEditor(ProjectDocument& document, int channelIndex, Transport& preview);
    ~SynthEditor() override;

    SynthEditor(const SynthEditor&) = delete;
    SynthEditor& operator=(const SynthEditor&) = delete;
    SynthEditor(SynthEditor&&) = delete;
    SynthEditor& operator=(SynthEditor&&) = delete;

    juce::Button& waveformButton(Waveform waveform);
    juce::Button& noteDownButton();
    juce::Button& noteUpButton();
    juce::Label& noteLabel();
    juce::Button& previewButton();
    ParameterCard& card(Parameter parameter);
    [[nodiscard]] juce::Rectangle<int> waveformArea() const; // where the waveform is drawn
    [[nodiscard]] juce::Rectangle<int> envelopeArea() const; // where the amp envelope is drawn

    static constexpr int drawnCycles = 3;     // periods in the waveform drawing
    static constexpr int pointsPerCycle = 64; // points per period, plus one at the end
    // The waveform drawing: drawnCycles periods from the left to the right edge of the area, its full height peak to
    // peak, starting at phase 0.
    [[nodiscard]] static std::vector<juce::Point<float>> waveformPoints(Waveform waveform, juce::Rectangle<float> area);
    // The amp envelope drawing: the start, the ends of attack, decay and sustain, and the end of release. Sustain gets
    // 30% of the width; attack, decay and release share the rest by their times, at least 4% each.
    [[nodiscard]] static std::array<juce::Point<float>, 5> envelopePoints(const SynthParams& synth,
                                                                          juce::Rectangle<float> area);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    static constexpr int waveformCount = 4;
    static constexpr int parameterCount = 7;

    void projectChanged(const Project& project) override;
    void refresh(const Project& project);    // shows the channel without writing back
    void setSynth(const SynthParams& synth); // writes through the document
    void paintWaveform(juce::Graphics& g) const;
    void paintEnvelope(juce::Graphics& g) const;

    ProjectDocument& document_;
    int channelIndex_;
    Transport& preview_;
    SynthParams shown_; // what the controls and the drawings show
    std::array<std::unique_ptr<juce::TextButton>, waveformCount> waveforms_;
    juce::TextButton noteDown_{"-"};
    juce::TextButton noteUp_{"+"};
    juce::Label note_;
    juce::TextButton previewButton_{"Preview"};
    std::array<std::unique_ptr<ParameterCard>, parameterCount> cards_;
    juce::Rectangle<int> waveformArea_;
    juce::Rectangle<int> envelopeArea_;

    JUCE_LEAK_DETECTOR(SynthEditor)
};
} // namespace beatrix
