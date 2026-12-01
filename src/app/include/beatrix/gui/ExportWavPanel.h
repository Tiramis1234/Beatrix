#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/engine/WavExporter.h>
#include <beatrix/gui/WavExportJob.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace beatrix
{
// The content of the Export WAV dialog: the sample rate and the number of loops, Export, which asks for the file and
// starts a WavExportJob, and a progress bar with Cancel while it runs. Message thread only; the document and the
// loader must outlive the panel, which cancels a running export when it is destroyed.
class ExportWavPanel final : public juce::Component, private juce::Timer
{
public:
    // Asks the user for the file to write and calls back with it, or with an empty file when the user cancels.
    using FileChooser = std::function<void(const std::function<void(const juce::File&)>& chosen)>;

    static constexpr int preferredWidth = 420;
    static constexpr int preferredHeight = 190;

    ExportWavPanel(ProjectDocument& document, const SampleLoader& loader, FileChooser chooseFile);
    ExportWavPanel(const ExportWavPanel&) = delete;
    ExportWavPanel& operator=(const ExportWavPanel&) = delete;
    ExportWavPanel(ExportWavPanel&&) = delete;
    ExportWavPanel& operator=(ExportWavPanel&&) = delete;
    ~ExportWavPanel() override;

    [[nodiscard]] WavExportSettings settings() const; // as the controls show it
    [[nodiscard]] double progress() const;            // what the progress bar shows, 0..1

    void resized() override;

private:
    void timerCallback() override;
    void startExport(const juce::File& target);
    void showResult(WavExportJob::Status status);
    void setRunning(bool running);

    ProjectDocument& document_;
    const SampleLoader& loader_;
    FileChooser chooseFile_;
    std::function<void(const juce::File&)> fileChosen_; // what Export hands the chooser
    juce::File target_;
    std::unique_ptr<WavExportJob> job_;
    double progress_ = 0.0; // read by the progress bar

    juce::Label rateCaption_;
    juce::ComboBox rate_;
    juce::Label loopsCaption_;
    juce::Slider loops_{juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft};
    juce::ProgressBar progressBar_{progress_};
    juce::Label status_;
    juce::TextButton cancel_{"Cancel"};
    juce::TextButton export_{"Export"};

    JUCE_LEAK_DETECTOR(ExportWavPanel)
};
} // namespace beatrix
