#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ChannelEdit.h>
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

const juce::String noSampleText{"No sample loaded"};

juce::String gainText(double decibels)
{
    return editorText::gain(static_cast<float>(decibels));
}

juce::String pitchText(double semitones)
{
    return editorText::pitch(static_cast<float>(semitones));
}
} // namespace

SamplerEditor::SamplerEditor(ProjectDocument& document, int channelIndex, Transport& preview, StreamOpener opener)
    : document_(document), channelIndex_(channelIndex), preview_(preview),
      chooseFile_([this](const auto& chosen) { chooseWithDialog(chosen); }),
      onChosen_([this](const juce::String& path) { setSamplePath(path); }), overview_(std::move(opener)),
      gain_("Gain", {minGainDb, maxGainDb}, gainText, juce::String::fromUTF8("-\xe2\x88\x9e"), "+6 dB"),
      pitch_("Pitch", {minPitchSemitones, maxPitchSemitones}, pitchText, pitchText(minPitchSemitones),
             pitchText(maxPitchSemitones))
{
    const juce::Font mono(juce::FontOptions(BeatrixLookAndFeel::monoFontName, pathFontHeight, juce::Font::plain));
    path_.setFont(mono);
    path_.setColour(juce::Label::textColourId, colours::cream);
    info_.setFont(mono);
    info_.setColour(juce::Label::textColourId, colours::muted);
    info_.setJustificationType(juce::Justification::centredRight);

    load_.onClick = [this] { chooseFile_(onChosen_); };
    previewButton_.onClick = [this] { preview_.previewChannel(channelIndex_); };
    previewButton_.setColour(juce::TextButton::buttonColourId, colours::cream);
    previewButton_.setColour(juce::TextButton::textColourOffId, colours::graphite);
    gain_.setChangeHandler([this](double decibels) { setGain(static_cast<float>(decibels)); });
    pitch_.slider().setRange(minPitchSemitones, maxPitchSemitones, 1.0); // whole semitones
    pitch_.setChangeHandler([this](double semitones) { setPitch(static_cast<float>(semitones)); });

    for (auto* child : {static_cast<juce::Component*>(&path_), static_cast<juce::Component*>(&info_),
                        static_cast<juce::Component*>(&load_), static_cast<juce::Component*>(&previewButton_),
                        static_cast<juce::Component*>(&overview_), static_cast<juce::Component*>(&gain_),
                        static_cast<juce::Component*>(&pitch_)})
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

ParameterCard& SamplerEditor::pitchCard()
{
    return pitch_;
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
    auto cards = area.removeFromBottom(cardHeight);
    const int cardWidth = (cards.getWidth() - gap) / 2;
    gain_.setBounds(cards.removeFromLeft(cardWidth));
    pitch_.setBounds(cards.removeFromRight(cardWidth));
    area.removeFromBottom(gap);
    overview_.setBounds(area);
}

void SamplerEditor::projectChanged(const Project& project)
{
    refresh(project);
}

// Reads the sample only when its path changed, so other edits do not read the file again.
void SamplerEditor::refresh(const Project& project)
{
    const Channel* channel = channelAt(project, channelIndex_);
    if (channel == nullptr)
    {
        return;
    }

    const SamplerParams& sampler = channel->sampler();
    if (shownPath_ != sampler.samplePath)
    {
        shownPath_ = sampler.samplePath;
        overview_.setPath(sampler.samplePath);
        const bool none = sampler.samplePath.isEmpty();
        const juce::String path = none ? noSampleText : sampler.samplePath;
        const juce::String info = none ? juce::String() : overview_.info();
        path_.setText(path, juce::dontSendNotification);
        info_.setText(info, juce::dontSendNotification);
    }
    gain_.setValue(sampler.gainDb);
    pitch_.setValue(sampler.pitchSemitones);
}

void SamplerEditor::setSamplePath(const juce::String& path)
{
    modifyChannel(document_, channelIndex_,
                  [&path](Channel& channel)
                  {
                      SamplerParams sampler = channel.sampler();
                      sampler.samplePath = path;
                      channel.setSampler(sampler);
                  });
}

void SamplerEditor::setGain(float decibels)
{
    modifyChannel(document_, channelIndex_,
                  [decibels](Channel& channel)
                  {
                      SamplerParams sampler = channel.sampler();
                      sampler.gainDb = decibels;
                      channel.setSampler(sampler);
                  });
}

void SamplerEditor::setPitch(float semitones)
{
    modifyChannel(document_, channelIndex_,
                  [semitones](Channel& channel)
                  {
                      SamplerParams sampler = channel.sampler();
                      sampler.pitchSemitones = semitones;
                      channel.setSampler(sampler);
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
