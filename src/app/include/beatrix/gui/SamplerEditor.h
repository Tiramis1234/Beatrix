#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/ParameterCard.h>
#include <beatrix/gui/SampleOverview.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <optional>

namespace beatrix
{
// The sampler view of the instrument editor: the sample's path and format, Load sample, Preview, the waveform, the
// gain and the pitch in whole semitones. It only writes samplePath; SampleManager loads the file for the engine.
// Message thread only.
class SamplerEditor final : public juce::Component, private ProjectDocument::Listener
{
public:
    // Asks the user for a sample file and calls back with its path; a cancelled choice never calls back.
    using FileChooser = std::function<void(const std::function<void(const juce::String& path)>& chosen)>;

    // The opener reads the sample for the waveform; the default file chooser opens the system dialog.
    SamplerEditor(ProjectDocument& document, int channelIndex, Transport& preview, StreamOpener opener);
    ~SamplerEditor() override;

    SamplerEditor(const SamplerEditor&) = delete;
    SamplerEditor& operator=(const SamplerEditor&) = delete;
    SamplerEditor(SamplerEditor&&) = delete;
    SamplerEditor& operator=(SamplerEditor&&) = delete;

    void setFileChooser(FileChooser chooser);

    juce::Label& pathLabel();
    juce::Label& infoLabel();
    juce::Button& loadButton();
    juce::Button& previewButton();
    SampleOverview& overview();
    ParameterCard& gainCard();
    ParameterCard& pitchCard();

    void resized() override;

private:
    void projectChanged(const Project& project) override;
    void refresh(const Project& project); // shows the channel without writing back
    void setSamplePath(const juce::String& path);
    void setGain(float decibels);
    void setPitch(float semitones);
    void chooseWithDialog(const std::function<void(const juce::String& path)>& chosen);

    ProjectDocument& document_;
    int channelIndex_;
    Transport& preview_;
    FileChooser chooseFile_;
    std::function<void(const juce::String& path)> onChosen_; // what a chosen file does
    std::unique_ptr<juce::FileChooser> dialog_;              // kept alive while the system dialog is open
    std::optional<juce::String> shownPath_;                  // the path the waveform shows, none before the first
    juce::Label path_;
    juce::Label info_;
    juce::TextButton load_{"Load sample"};
    juce::TextButton previewButton_{"Preview"};
    SampleOverview overview_;
    ParameterCard gain_;
    ParameterCard pitch_;

    JUCE_LEAK_DETECTOR(SamplerEditor)
};
} // namespace beatrix
