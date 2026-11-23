#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/ParameterCard.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/Channel.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace beatrix
{
// Asks the user for a sample file and calls onChosen with its full path, or with an empty path when the user cancels.
// The default one opens a juce::FileChooser; tests inject one that answers at once.
using SampleChooser = std::function<void(const std::function<void(const juce::String& path)>& onChosen)>;

// The waveform of the loaded sample as bars of its peaks (peakBars), centred on the middle line.
class SampleWaveformView final : public juce::Component
{
public:
    static constexpr float barInset = 16.0F; // keeps the loudest bar off the edges
    static constexpr float barGap = 2.0F;

    void setPeaks(const std::vector<float>& peaks);
    void paint(juce::Graphics& g) override;

private:
    std::vector<float> peaks_;

    JUCE_LEAK_DETECTOR(SampleWaveformView)
};

// The sampler view of the instrument editor (mockup: docs/ui/sampler-editor.png): the file with its format, Load
// sample, Preview, the waveform with a time ruler, and the gain. It writes the channel's SamplerParams through the
// document; InstrumentEditor calls refresh() with the channel whenever the project changes.
class SamplerEditor final : public juce::Component
{
public:
    static constexpr int waveformBars = 120;

    SamplerEditor(ProjectDocument& document, int channelIndex, Transport& preview);

    // Replaces how files are read and chosen, and reads the shown file again with the new opener.
    void setSampleSources(const StreamOpener& open, const SampleChooser& choose);
    void refresh(const Channel& channel); // shows the channel without writing back

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void chooseWithDialog(const std::function<void(const juce::String& path)>& onChosen);
    void loadSample();
    template <typename Change>
    void edit(const Change& change); // writes the changed SamplerParams through the document
    void showSample();               // reads the file the shown path names

    ProjectDocument& document_;
    int channelIndex_;
    Transport& preview_;
    StreamOpener open_;
    SampleChooser choose_;
    std::unique_ptr<juce::FileChooser> fileChooser_; // kept while the dialog is open
    juce::String shownPath_;

    juce::Label fileName_;
    juce::Label info_;
    juce::TextButton load_{"Load sample"};
    juce::TextButton previewButton_{"Preview"};
    SampleWaveformView waveform_;
    juce::Label rulerStart_;
    juce::Label rulerEnd_;
    ParameterCard gain_;

    JUCE_LEAK_DETECTOR(SamplerEditor)
};
} // namespace beatrix
