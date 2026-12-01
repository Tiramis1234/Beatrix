#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ExportWavPanel.h>

#include <array>
#include <cstddef>
#include <utility>

namespace beatrix
{
namespace
{
constexpr std::array rates{44100.0, 48000.0}; // item i of the rate box is rates[i]
constexpr int minLoops = 1;
constexpr int maxLoops = 16;
constexpr int padding = 16;
constexpr int rowHeight = 28;
constexpr int gap = 10;
constexpr int captionWidth = 110;
constexpr int buttonWidth = 90;
constexpr int refreshRateHz = 30;

void setUpCaption(juce::Label& caption, const juce::String& text)
{
    caption.setText(text, juce::dontSendNotification);
    caption.setColour(juce::Label::textColourId, colours::muted);
}
} // namespace

ExportWavPanel::ExportWavPanel(ProjectDocument& document, const SampleLoader& loader, FileChooser chooseFile)
    : document_(document), loader_(loader), chooseFile_(std::move(chooseFile))
{
    rateCaption_.setComponentID("sampleRateCaption");
    setUpCaption(rateCaption_, "Sample rate");
    addAndMakeVisible(rateCaption_);
    rate_.setComponentID("sampleRate");
    rate_.addItem("44.1 kHz", 1);
    rate_.addItem("48 kHz", 2);
    rate_.setSelectedItemIndex(0, juce::dontSendNotification);
    addAndMakeVisible(rate_);

    loopsCaption_.setComponentID("loopsCaption");
    setUpCaption(loopsCaption_, "Loops");
    addAndMakeVisible(loopsCaption_);
    loops_.setComponentID("loops");
    loops_.setRange(minLoops, maxLoops, 1.0);
    loops_.setValue(WavExportSettings{}.loops, juce::dontSendNotification);
    addAndMakeVisible(loops_);

    progressBar_.setComponentID("progress");
    addAndMakeVisible(progressBar_);
    status_.setComponentID("status");
    addAndMakeVisible(status_);

    cancel_.setComponentID("cancel");
    cancel_.onClick = [this] { job_->cancel(); };
    addAndMakeVisible(cancel_);

    export_.setComponentID("export");
    export_.setColour(juce::TextButton::buttonColourId, colours::cream);
    export_.setColour(juce::TextButton::textColourOffId, colours::graphite);
    export_.onClick = [this]
    {
        // The chooser may answer after the dialog has been closed.
        chooseFile_(
            [safeThis = juce::Component::SafePointer<ExportWavPanel>(this)](const juce::File& target)
            {
                if (safeThis != nullptr && target != juce::File())
                {
                    safeThis->startExport(target);
                }
            });
    };
    addAndMakeVisible(export_);

    setRunning(false);
    setSize(preferredWidth, preferredHeight);
}

ExportWavPanel::~ExportWavPanel() = default;

WavExportSettings ExportWavPanel::settings() const
{
    return {.sampleRate = rates.at(static_cast<std::size_t>(rate_.getSelectedItemIndex())),
            .loops = static_cast<int>(loops_.getValue())};
}

double ExportWavPanel::progress() const
{
    return progress_;
}

void ExportWavPanel::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto rateRow = area.removeFromTop(rowHeight);
    rateCaption_.setBounds(rateRow.removeFromLeft(captionWidth));
    rate_.setBounds(rateRow);
    area.removeFromTop(gap);
    auto loopsRow = area.removeFromTop(rowHeight);
    loopsCaption_.setBounds(loopsRow.removeFromLeft(captionWidth));
    loops_.setBounds(loopsRow);
    area.removeFromTop(gap);
    progressBar_.setBounds(area.removeFromTop(rowHeight));
    auto buttons = area.removeFromBottom(rowHeight);
    export_.setBounds(buttons.removeFromRight(buttonWidth));
    buttons.removeFromRight(gap);
    cancel_.setBounds(buttons.removeFromRight(buttonWidth));
    status_.setBounds(area);
}

void ExportWavPanel::startExport(const juce::File& target)
{
    target_ = target;
    progress_ = 0.0;
    status_.setText({}, juce::dontSendNotification);
    job_ = std::make_unique<WavExportJob>(document_.project(), settings(), loader_, target);
    job_->start();
    setRunning(true);
    startTimerHz(refreshRateHz);
}

// The job runs on its own thread; polling keeps every component on the message thread.
void ExportWavPanel::timerCallback()
{
    // The status first: a finished job has already set its final progress.
    const auto status = job_->status();
    progress_ = job_->progress();
    if (status != WavExportJob::Status::running)
    {
        stopTimer();
        showResult(status);
        setRunning(false);
    }
}

void ExportWavPanel::showResult(WavExportJob::Status status)
{
    juce::String text;
    if (status == WavExportJob::Status::succeeded)
    {
        text = "Exported " + target_.getFileName() + ".";
        const auto silent = job_->silentChannels();
        if (!silent.isEmpty())
        {
            text << " Silent, the sample did not load: " << silent.joinIntoString(", ") << ".";
        }
    }
    else if (status == WavExportJob::Status::cancelled)
    {
        text = "Export cancelled.";
    }
    else
    {
        text = "Could not write " + target_.getFileName() + ".";
    }
    status_.setText(text, juce::dontSendNotification);
}

void ExportWavPanel::setRunning(bool running)
{
    rate_.setEnabled(!running);
    loops_.setEnabled(!running);
    export_.setEnabled(!running);
    cancel_.setEnabled(running);
}
} // namespace beatrix
