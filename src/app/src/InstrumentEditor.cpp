#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/model/InstrumentParams.h>

#include <juce_core/juce_core.h>

#include <memory>

namespace beatrix
{
namespace
{
constexpr int headerHeight = 56;
constexpr int padding = 20;
constexpr int nameWidth = 160;
constexpr int switchWidth = 80;
constexpr int switchHeight = 22;
constexpr float nameFontHeight = 18.0F;
constexpr float hintFontHeight = 11.0F;

std::unique_ptr<juce::InputStream> openFile(const juce::String& path)
{
    return juce::File(path).createInputStream();
}

juce::String hintFor(InstrumentType type)
{
    return type == InstrumentType::synth
               ? juce::String::fromUTF8(
                     "Monophonic \xc2\xb7 gate = one step \xc2\xb7 a retrigger restarts the envelope")
               : juce::String::fromUTF8("One-shot \xc2\xb7 a retrigger cuts the previous voice");
}
} // namespace

InstrumentEditor::InstrumentEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex),
      samplerEditor_(document, channelIndex, preview, [](const juce::String& path) { return openFile(path); }),
      synthEditor_(document, channelIndex, preview)
{
    name_.setFont(juce::FontOptions(BeatrixLookAndFeel::uiFontName, nameFontHeight, juce::Font::bold));
    name_.setColour(juce::Label::textColourId, colours::cream);
    hint_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, hintFontHeight, juce::Font::plain));
    hint_.setColour(juce::Label::textColourId, colours::muted);
    hint_.setJustificationType(juce::Justification::centredRight);
    for (auto* button : {&sampler_, &synth_})
    {
        button->setColour(juce::TextButton::buttonOnColourId, colours::line);
        button->setColour(juce::TextButton::textColourOffId, colours::muted);
        button->setColour(juce::TextButton::textColourOnId, colours::cream);
    }
    sampler_.onClick = [this] { setInstrument(InstrumentType::sampler); };
    synth_.onClick = [this] { setInstrument(InstrumentType::synth); };

    for (auto* child : {static_cast<juce::Component*>(&name_), static_cast<juce::Component*>(&hint_),
                        static_cast<juce::Component*>(&sampler_), static_cast<juce::Component*>(&synth_)})
    {
        addAndMakeVisible(child);
    }
    addChildComponent(samplerEditor_);
    addChildComponent(synthEditor_);
    refresh(document_.project());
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

juce::Label& InstrumentEditor::nameLabel()
{
    return name_;
}

juce::Button& InstrumentEditor::samplerButton()
{
    return sampler_;
}

juce::Button& InstrumentEditor::synthButton()
{
    return synth_;
}

SamplerEditor& InstrumentEditor::samplerEditor()
{
    return samplerEditor_;
}

SynthEditor& InstrumentEditor::synthEditor()
{
    return synthEditor_;
}

void InstrumentEditor::paint(juce::Graphics& g)
{
    g.fillAll(colours::panel);
    g.setColour(colours::line);
    g.drawHorizontalLine(headerHeight - 1, 0.0F, static_cast<float>(getWidth()));
}

void InstrumentEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop(headerHeight).reduced(padding, 0);
    name_.setBounds(header.removeFromLeft(nameWidth));
    const auto switchArea = [&header]
    { return header.removeFromLeft(switchWidth).withSizeKeepingCentre(switchWidth, switchHeight); };
    sampler_.setBounds(switchArea());
    synth_.setBounds(switchArea());
    hint_.setBounds(header);
    samplerEditor_.setBounds(area);
    synthEditor_.setBounds(area);
}

void InstrumentEditor::projectChanged(const Project& project)
{
    refresh(project);
}

void InstrumentEditor::refresh(const Project& project)
{
    if (channelIndex_ >= project.channelCount())
    {
        return;
    }

    const Channel& channel = project.channel(channelIndex_);
    const bool isSynth = channel.instrument() == InstrumentType::synth;
    name_.setText(channel.name(), juce::dontSendNotification);
    hint_.setText(hintFor(channel.instrument()), juce::dontSendNotification);
    sampler_.setToggleState(!isSynth, juce::dontSendNotification);
    synth_.setToggleState(isSynth, juce::dontSendNotification);
    samplerEditor_.setVisible(!isSynth);
    synthEditor_.setVisible(isSynth);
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
} // namespace beatrix
