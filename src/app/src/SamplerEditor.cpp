#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorStyle.h>
#include <beatrix/gui/SampleOverview.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/gui/ValueText.h>

#include <functional>
#include <initializer_list>
#include <memory>
#include <utility>
#include <vector>

namespace beatrix
{
namespace
{
constexpr int padding = 20;
constexpr int gap = 12;
constexpr int fileRowHeight = 36;
constexpr int fileTextInset = 14;
constexpr int infoWidth = 240;
constexpr int loadWidth = 116;
constexpr int previewWidth = 96;
constexpr int waveformHeight = 200;
constexpr int rulerHeight = 24;
constexpr int rulerLabelWidth = 120;
constexpr int gainWidth = 430;
constexpr double millisecondsPerSecond = 1000.0;

const LabelStyle fileStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                           .height = 14.0F,
                           .bold = true,
                           .colour = colours::cream,
                           .justification = juce::Justification::centredLeft};
const LabelStyle smallLeftStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                                .height = 11.0F,
                                .bold = false,
                                .colour = colours::muted,
                                .justification = juce::Justification::centredLeft};
const LabelStyle smallRightStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                                 .height = 11.0F,
                                 .bold = false,
                                 .colour = colours::muted,
                                 .justification = juce::Justification::centredRight};

// Only an absolute path is opened: a relative one would depend on the working directory.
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

// The box around the file name and its format.
juce::Rectangle<int> fileBoxOf(juce::Rectangle<int> fileRow)
{
    return fileRow.withWidth(fileRow.getWidth() - loadWidth - previewWidth - (gap * 2));
}
} // namespace

// The write is a named function, not a temporary in the call, so mutation testing reports only the call (ADR-0037).
template <typename Change>
void SamplerEditor::edit(const Change& change)
{
    const std::function<void(Project&)> write = [this, &change](Project& project)
    {
        if (channelIndex_ >= project.channelCount())
        {
            return; // the channel is gone; its window is about to close
        }
        auto& channel = project.channel(channelIndex_);
        auto params = channel.sampler();
        change(params);
        channel.setSampler(params);
    };
    document_.modify(write);
}

void SampleWaveformView::setPeaks(const std::vector<float>& peaks)
{
    peaks_ = peaks;
    repaint();
}

void SampleWaveformView::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    paintPanel(g, bounds, colours::graphite);
    const auto bars = peakBars(peaks_, bounds.reduced(barInset), barGap);
    g.setColour(colours::accent);
    for (const auto& bar : bars)
    {
        g.fillRect(bar);
    }
}

SamplerEditor::SamplerEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex), preview_(preview), open_(openFile),
      choose_([this](const std::function<void(const juce::String&)>& onChosen) { chooseWithDialog(onChosen); }),
      gain_("samplerGain", "Gain", juce::CharPointer_UTF8("-\xe2\x88\x9e"), "+6 dB")
{
    setComponentIds({{this, "samplerEditor"},
                     {&fileName_, "sampleFile"},
                     {&info_, "sampleInfo"},
                     {&load_, "loadSample"},
                     {&previewButton_, "samplerPreview"},
                     {&waveform_, "sampleWaveform"},
                     {&rulerStart_, "rulerStart"},
                     {&rulerEnd_, "rulerEnd"}});
    applyLabelStyle(fileName_, fileStyle);
    applyLabelStyle(info_, smallRightStyle);
    applyLabelStyle(rulerStart_, smallLeftStyle);
    applyLabelStyle(rulerEnd_, smallRightStyle);
    const juce::String start = durationText(0.0);
    rulerStart_.setText(start, juce::dontSendNotification);

    load_.onClick = [this] { loadSample(); };
    previewButton_.setColour(juce::TextButton::buttonColourId, colours::cream);
    previewButton_.setColour(juce::TextButton::textColourOffId, colours::graphite);
    previewButton_.onClick = [this] { preview_.previewChannel(channelIndex_); };

    auto& gainSlider = gain_.slider();
    gainSlider.setRange(minGainDb, maxGainDb);
    gainSlider.setDoubleClickReturnValue(true, 0.0);
    gainSlider.textFromValueFunction = decibelText;
    const std::function<void(double)> onGain = [this](double value)
    { edit([value](SamplerParams& params) { params.gainDb = static_cast<float>(value); }); };
    gain_.setOnChange(onGain);

    for (auto* child : std::initializer_list<juce::Component*>{&fileName_, &info_, &load_, &previewButton_, &waveform_,
                                                               &rulerStart_, &rulerEnd_, &gain_})
    {
        addAndMakeVisible(child);
    }
}

void SamplerEditor::setSampleSources(const StreamOpener& open, const SampleChooser& choose)
{
    open_ = open;
    choose_ = choose;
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
    const juce::String name = shownPath_.isEmpty() ? juce::String("No sample") : fileNameOf(shownPath_);
    const juce::String info = sampleInfoText(overview);
    const juce::String length =
        overview.isValid() ? durationText(overview.lengthSeconds * millisecondsPerSecond) : juce::String();
    fileName_.setText(name, juce::dontSendNotification);
    fileName_.setTooltip(shownPath_);
    info_.setText(info, juce::dontSendNotification);
    rulerEnd_.setText(length, juce::dontSendNotification);
    waveform_.setPeaks(overview.peaks);
}

void SamplerEditor::loadSample()
{
    // The chooser may answer after the editor has closed; then the choice is dropped, like a cancelled one.
    const juce::Component::SafePointer<SamplerEditor> safeThis(this);
    const std::function<void(const juce::String&)> onChosen = [safeThis](const juce::String& path)
    {
        if (safeThis != nullptr && path.isNotEmpty())
        {
            safeThis->edit([&path](SamplerParams& params) { params.samplePath = path; });
        }
    };
    choose_(onChosen);
}

void SamplerEditor::chooseWithDialog(const std::function<void(const juce::String& path)>& onChosen)
{
    auto chooser = std::make_unique<juce::FileChooser>("Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
    fileChooser_ = std::move(chooser);
    // A cancelled dialog gives an empty file, whose path is empty.
    const std::function<void(const juce::FileChooser&)> finished = [onChosen](const juce::FileChooser& dialog)
    { onChosen(dialog.getResult().getFullPathName()); };
    fileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              finished);
}

void SamplerEditor::paint(juce::Graphics& g)
{
    const auto fileRow = getLocalBounds().reduced(padding).removeFromTop(fileRowHeight);
    paintPanel(g, fileBoxOf(fileRow).toFloat(), colours::graphite);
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
