#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/InstrumentEditor.h>

#include <utility>

namespace beatrix
{
namespace
{
constexpr int padding = 20;
constexpr int nameWidth = 130;
constexpr int typeHeight = 28;
constexpr int samplerTypeWidth = 86;
constexpr int synthTypeWidth = 72;
constexpr int typeGap = 4;
constexpr float nameFontHeight = 18.0F;
constexpr float subtitleFontHeight = 11.0F;

const juce::String samplerSubtitle(juce::CharPointer_UTF8("One-shot \xc2\xb7 a retrigger cuts the previous voice"));
const juce::String synthSubtitle(
    juce::CharPointer_UTF8("Monophonic \xc2\xb7 gate = one step \xc2\xb7 a retrigger restarts the envelope"));
} // namespace

InstrumentEditor::InstrumentEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex), sampler_(document, channelIndex, preview),
      synth_(document, channelIndex, preview)
{
    name_.setComponentID("channelName");
    name_.setFont(juce::FontOptions(BeatrixLookAndFeel::uiFontName, nameFontHeight, juce::Font::bold));
    name_.setColour(juce::Label::textColourId, colours::cream);
    name_.setBorderSize({});

    samplerType_.setComponentID("typeSampler");
    samplerType_.onClick = [this] { setInstrument(InstrumentType::sampler); };
    synthType_.setComponentID("typeSynth");
    synthType_.onClick = [this] { setInstrument(InstrumentType::synth); };

    subtitle_.setComponentID("subtitle");
    subtitle_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, subtitleFontHeight, juce::Font::plain));
    subtitle_.setColour(juce::Label::textColourId, colours::muted);
    subtitle_.setJustificationType(juce::Justification::centredRight);
    subtitle_.setBorderSize({});

    addAndMakeVisible(name_);
    addAndMakeVisible(samplerType_);
    addAndMakeVisible(synthType_);
    addAndMakeVisible(subtitle_);
    addChildComponent(sampler_);
    addChildComponent(synth_);

    setSize(editorWidth, samplerHeight);
    projectChanged(document_.project());
    document_.addListener(this);
}

InstrumentEditor::~InstrumentEditor()
{
    document_.removeListener(this);
}

int InstrumentEditor::channelIndex() const
{
    return channelIndex_;
}

void InstrumentEditor::setSampleSources(StreamOpener open, SampleChooser choose)
{
    sampler_.setSampleSources(std::move(open), std::move(choose));
}

void InstrumentEditor::projectChanged(const Project& project)
{
    if (channelIndex_ >= project.channelCount())
    {
        return;
    }

    const auto& channel = project.channel(channelIndex_);
    const bool isSampler = channel.instrument() == InstrumentType::sampler;
    name_.setText(channel.name(), juce::dontSendNotification);
    samplerType_.setToggleState(isSampler, juce::dontSendNotification);
    synthType_.setToggleState(!isSampler, juce::dontSendNotification);
    subtitle_.setText(isSampler ? samplerSubtitle : synthSubtitle, juce::dontSendNotification);
    sampler_.refresh(channel);
    synth_.refresh(channel);
    sampler_.setVisible(isSampler);
    synth_.setVisible(!isSampler);
    setSize(editorWidth, isSampler ? samplerHeight : synthHeight);
}

void InstrumentEditor::setInstrument(InstrumentType type)
{
    document_.modify(
        [this, type](Project& project)
        {
            if (channelIndex_ < project.channelCount())
            {
                project.channel(channelIndex_).setInstrument(type);
            }
        });
}

void InstrumentEditor::paint(juce::Graphics& g)
{
    g.fillAll(colours::graphite);
    g.setColour(colours::line);
    g.fillRect(0, headerHeight, getWidth(), 1);
}

void InstrumentEditor::resized()
{
    auto header = getLocalBounds().removeFromTop(headerHeight).reduced(padding, 0);
    name_.setBounds(header.removeFromLeft(nameWidth));
    samplerType_.setBounds(header.removeFromLeft(samplerTypeWidth).withSizeKeepingCentre(samplerTypeWidth, typeHeight));
    header.removeFromLeft(typeGap);
    synthType_.setBounds(header.removeFromLeft(synthTypeWidth).withSizeKeepingCentre(synthTypeWidth, typeHeight));
    header.removeFromLeft(padding);
    subtitle_.setBounds(header);

    const auto body = getLocalBounds().withTrimmedTop(headerHeight + 1);
    sampler_.setBounds(body);
    synth_.setBounds(body);
}
} // namespace beatrix
