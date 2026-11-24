#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorText.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/model/InstrumentParams.h>

#include <memory>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int padding = 20;
constexpr int rowHeight = 36;
constexpr int gap = 12;
constexpr int loadWidth = 110;
constexpr int previewWidth = 92;
constexpr int infoWidth = 200;
constexpr int cardHeight = 96;
constexpr float pathFontHeight = 13.0F;

juce::String gainText(double decibels)
{
    return editorText::gain(static_cast<float>(decibels));
}
} // namespace

SamplerEditor::SamplerEditor(ProjectDocument& document, int channelIndex, Transport& preview, StreamOpener opener)
    : document_(document), channelIndex_(channelIndex), preview_(preview),
      chooseFile_([this](const auto& chosen) { chooseWithDialog(chosen); }), overview_(std::move(opener)),
      gain_("Gain", {minGainDb, maxGainDb}, gainText, juce::String::fromUTF8("-\xe2\x88\x9e"), "+6 dB")
{
    const juce::FontOptions mono(BeatrixLookAndFeel::monoFontName, pathFontHeight, juce::Font::plain);
    path_.setFont(mono);
    path_.setColour(juce::Label::textColourId, colours::cream);
    info_.setFont(mono);
    info_.setColour(juce::Label::textColourId, colours::muted);
    info_.setJustificationType(juce::Justification::centredRight);

    load_.onClick = [this] { chooseFile_([this](const juce::String& path) { setSamplePath(path); }); };
    previewButton_.onClick = [this] { preview_.previewChannel(channelIndex_); };
    previewButton_.setColour(juce::TextButton::buttonColourId, colours::cream);
    previewButton_.setColour(juce::TextButton::textColourOffId, colours::graphite);
    gain_.onChange = [this](double decibels) { setGain(static_cast<float>(decibels)); };

    for (auto* child : {static_cast<juce::Component*>(&path_), static_cast<juce::Component*>(&info_),
                        static_cast<juce::Component*>(&load_), static_cast<juce::Component*>(&previewButton_),
                        static_cast<juce::Component*>(&overview_), static_cast<juce::Component*>(&gain_)})
    {
        addAndMakeVisible(child);
    }
    refresh(document_.project());
    document_.addListener(this);
}

SamplerEditor::~SamplerEditor()
{
    document_.removeListener(this);
}

void SamplerEditor::setFileChooser(FileChooser chooser)
{
    chooseFile_ = std::move(chooser);
}

juce::Label& SamplerEditor::pathLabel()
{
    return path_;
}

juce::Label& SamplerEditor::infoLabel()
{
    return info_;
}

juce::Button& SamplerEditor::loadButton()
{
    return load_;
}

juce::Button& SamplerEditor::previewButton()
{
    return previewButton_;
}

SampleOverview& SamplerEditor::overview()
{
    return overview_;
}

ParameterCard& SamplerEditor::gainCard()
{
    return gain_;
}

void SamplerEditor::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto top = area.removeFromTop(rowHeight);
    previewButton_.setBounds(top.removeFromRight(previewWidth));
    top.removeFromRight(gap);
    load_.setBounds(top.removeFromRight(loadWidth));
    top.removeFromRight(gap);
    info_.setBounds(top.removeFromRight(infoWidth));
    path_.setBounds(top);
    area.removeFromTop(gap);
    gain_.setBounds(area.removeFromBottom(cardHeight).withWidth(area.getWidth() / 2));
    area.removeFromBottom(gap);
    overview_.setBounds(area);
}

void SamplerEditor::projectChanged(const Project& project)
{
    refresh(project);
}

void SamplerEditor::refresh(const Project& project)
{
    if (channelIndex_ >= project.channelCount())
    {
        return;
    }

    const SamplerParams& sampler = project.channel(channelIndex_).sampler();
    if (sampler.samplePath != shownPath_ || path_.getText().isEmpty())
    {
        shownPath_ = sampler.samplePath;
        overview_.setPath(shownPath_);
        path_.setText(shownPath_.isEmpty() ? "No sample loaded" : shownPath_, juce::dontSendNotification);
        info_.setText(shownPath_.isEmpty() ? juce::String() : overview_.info(), juce::dontSendNotification);
    }
    gain_.setValue(sampler.gainDb);
}

void SamplerEditor::setSamplePath(const juce::String& path)
{
    document_.modify(
        [this, &path](Project& project)
        {
            if (channelIndex_ < project.channelCount())
            {
                SamplerParams sampler = project.channel(channelIndex_).sampler();
                sampler.samplePath = path;
                project.channel(channelIndex_).setSampler(sampler);
            }
        });
}

void SamplerEditor::setGain(float decibels)
{
    document_.modify(
        [this, decibels](Project& project)
        {
            if (channelIndex_ < project.channelCount())
            {
                SamplerParams sampler = project.channel(channelIndex_).sampler();
                sampler.gainDb = decibels;
                project.channel(channelIndex_).setSampler(sampler);
            }
        });
}

// GCOVR_EXCL_START: opens the system file dialog, which the tests replace with setFileChooser()
void SamplerEditor::chooseWithDialog(const std::function<void(const juce::String& path)>& chosen)
{
    dialog_ = std::make_unique<juce::FileChooser>("Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
    dialog_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [chosen](const juce::FileChooser& dialog)
                         {
                             const auto file = dialog.getResult();
                             if (file != juce::File())
                             {
                                 chosen(file.getFullPathName());
                             }
                         });
}
// GCOVR_EXCL_STOP
} // namespace beatrix
