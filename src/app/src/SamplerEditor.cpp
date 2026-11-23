#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/SampleOverview.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/gui/ValueText.h>

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int padding = 20;
constexpr int gap = 12;
constexpr float cornerSize = 6.0F;
constexpr int fileRowHeight = 36;
constexpr int fileTextInset = 14;
constexpr int infoWidth = 240;
constexpr int loadWidth = 116;
constexpr int previewWidth = 96;
constexpr int waveformHeight = 200;
constexpr int rulerHeight = 24;
constexpr int rulerLabelWidth = 120;
constexpr int gainWidth = 430;
constexpr float barGap = 2.0F;
constexpr float barInset = 16.0F; // keeps the loudest bar off the edges
constexpr float fileFontHeight = 14.0F;
constexpr float smallFontHeight = 11.0F;
constexpr double millisecondsPerSecond = 1000.0;

std::unique_ptr<juce::InputStream> openFile(const juce::String& path)
{
    if (!juce::File::isAbsolutePath(path))
    {
        return nullptr;
    }
    return juce::File(path).createInputStream();
}

// The last part of the path, with either kind of separator.
juce::String fileNameOf(const juce::String& path)
{
    return path.fromLastOccurrenceOf("/", false, false).fromLastOccurrenceOf("\\", false, false);
}

void setUpSmallLabel(juce::Label& label, const juce::String& id, juce::Justification justification)
{
    label.setComponentID(id);
    label.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, smallFontHeight, juce::Font::plain));
    label.setColour(juce::Label::textColourId, colours::muted);
    label.setJustificationType(justification);
}

// The box around the file name and its format.
juce::Rectangle<int> fileBoxOf(juce::Rectangle<int> fileRow)
{
    return fileRow.withWidth(fileRow.getWidth() - loadWidth - previewWidth - (gap * 2));
}
} // namespace

void SampleWaveformView::setPeaks(std::vector<float> peaks)
{
    peaks_ = std::move(peaks);
    repaint();
}

void SampleWaveformView::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(colours::graphite);
    g.fillRoundedRectangle(bounds, cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(bounds.reduced(0.5F), cornerSize, 1.0F);

    if (peaks_.empty())
    {
        return;
    }
    const auto area = bounds.reduced(barInset);
    const float slot = area.getWidth() / static_cast<float>(peaks_.size());
    const float width = std::max(1.0F, slot - barGap);
    g.setColour(colours::accent);
    for (std::size_t bar = 0; bar < peaks_.size(); ++bar)
    {
        const float height = std::min(peaks_[bar], 1.0F) * area.getHeight();
        const float x = area.getX() + (static_cast<float>(bar) * slot);
        g.fillRect(juce::Rectangle<float>(x, area.getCentreY() - (height / 2.0F), width, height));
    }
}

SamplerEditor::SamplerEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex), preview_(preview), open_(openFile),
      choose_([this](const std::function<void(const juce::String&)>& onChosen) { chooseWithDialog(onChosen); }),
      gain_("samplerGain", "Gain", juce::CharPointer_UTF8("-\xe2\x88\x9e"), "+6 dB")
{
    setComponentID("samplerEditor");

    fileName_.setComponentID("sampleFile");
    fileName_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, fileFontHeight, juce::Font::bold));
    fileName_.setColour(juce::Label::textColourId, colours::cream);
    setUpSmallLabel(info_, "sampleInfo", juce::Justification::centredRight);
    setUpSmallLabel(rulerStart_, "rulerStart", juce::Justification::centredLeft);
    setUpSmallLabel(rulerEnd_, "rulerEnd", juce::Justification::centredRight);
    rulerStart_.setText(durationText(0.0), juce::dontSendNotification);
    waveform_.setComponentID("sampleWaveform");

    load_.setComponentID("loadSample");
    load_.onClick = [this] { loadSample(); };
    previewButton_.setComponentID("samplerPreview");
    previewButton_.setColour(juce::TextButton::buttonColourId, colours::cream);
    previewButton_.setColour(juce::TextButton::textColourOffId, colours::graphite);
    previewButton_.onClick = [this] { preview_.previewChannel(channelIndex_); };

    auto& gainSlider = gain_.slider();
    gainSlider.setRange(minGainDb, maxGainDb);
    gainSlider.setDoubleClickReturnValue(true, 0.0);
    gainSlider.textFromValueFunction = decibelText;
    gain_.onChange = [this](double value)
    { edit([value](SamplerParams& params) { params.gainDb = static_cast<float>(value); }); };

    for (auto* child : std::initializer_list<juce::Component*>{&fileName_, &info_, &load_, &previewButton_, &waveform_,
                                                               &rulerStart_, &rulerEnd_, &gain_})
    {
        addAndMakeVisible(child);
    }
    showSample();
}

void SamplerEditor::setSampleSources(StreamOpener open, SampleChooser choose)
{
    open_ = std::move(open);
    choose_ = std::move(choose);
    showSample();
}

void SamplerEditor::refresh(const Channel& channel)
{
    const auto& params = channel.sampler();
    gain_.setValue(params.gainDb);
    if (params.samplePath != shownPath_)
    {
        shownPath_ = params.samplePath;
        showSample();
    }
}

void SamplerEditor::showSample()
{
    const auto overview = readSampleOverview(open_, shownPath_, waveformBars);
    fileName_.setText(shownPath_.isEmpty() ? juce::String("No sample") : fileNameOf(shownPath_),
                      juce::dontSendNotification);
    fileName_.setTooltip(shownPath_);
    info_.setText(sampleInfoText(overview), juce::dontSendNotification);
    rulerEnd_.setText(overview.isValid() ? durationText(overview.lengthSeconds * millisecondsPerSecond)
                                         : juce::String(),
                      juce::dontSendNotification);
    waveform_.setPeaks(overview.peaks);
}

void SamplerEditor::loadSample()
{
    // The chooser may answer after the editor has closed; then the choice is dropped.
    choose_(
        [safeThis = juce::Component::SafePointer<SamplerEditor>(this)](const juce::String& path)
        {
            if (safeThis != nullptr)
            {
                safeThis->edit([&path](SamplerParams& params) { params.samplePath = path; });
            }
        });
}

void SamplerEditor::chooseWithDialog(const std::function<void(const juce::String& path)>& onChosen)
{
    fileChooser_ = std::make_unique<juce::FileChooser>("Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
    fileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [onChosen](const juce::FileChooser& chooser)
                              {
                                  const auto file = chooser.getResult();
                                  if (file != juce::File())
                                  {
                                      onChosen(file.getFullPathName());
                                  }
                              });
}

void SamplerEditor::edit(const std::function<void(SamplerParams&)>& change)
{
    document_.modify(
        [this, &change](Project& project)
        {
            if (channelIndex_ >= project.channelCount())
            {
                return; // the channel is gone; its window is about to close
            }
            auto& channel = project.channel(channelIndex_);
            auto params = channel.sampler();
            change(params);
            channel.setSampler(params);
        });
}

void SamplerEditor::paint(juce::Graphics& g)
{
    auto fileRow = getLocalBounds().reduced(padding).removeFromTop(fileRowHeight);
    const auto box = fileBoxOf(fileRow).toFloat();
    g.setColour(colours::graphite);
    g.fillRoundedRectangle(box, cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(box.reduced(0.5F), cornerSize, 1.0F);
}

void SamplerEditor::resized()
{
    auto area = getLocalBounds().reduced(padding);

    auto fileRow = area.removeFromTop(fileRowHeight);
    auto box = fileBoxOf(fileRow).reduced(fileTextInset, 0);
    info_.setBounds(box.removeFromRight(infoWidth));
    fileName_.setBounds(box);
    fileRow.removeFromLeft(fileBoxOf(fileRow).getWidth() + gap);
    load_.setBounds(fileRow.removeFromLeft(loadWidth));
    fileRow.removeFromLeft(gap);
    previewButton_.setBounds(fileRow);

    area.removeFromTop(gap);
    waveform_.setBounds(area.removeFromTop(waveformHeight));
    auto ruler = area.removeFromTop(rulerHeight);
    rulerStart_.setBounds(ruler.removeFromLeft(rulerLabelWidth));
    rulerEnd_.setBounds(ruler.removeFromRight(rulerLabelWidth));

    area.removeFromTop(gap);
    gain_.setBounds(area.removeFromTop(ParameterCard::preferredHeight).removeFromLeft(gainWidth));
}
} // namespace beatrix
