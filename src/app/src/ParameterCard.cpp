#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorStyle.h>
#include <beatrix/gui/ParameterCard.h>

namespace beatrix
{
namespace
{
constexpr int padding = 16;
constexpr int rowHeight = 20;
constexpr int sliderHeight = 24;
constexpr int rangeHeight = 16;

const LabelStyle titleStyle{.typeface = BeatrixLookAndFeel::uiFontName,
                            .height = 14.0F,
                            .bold = false,
                            .colour = colours::cream,
                            .justification = juce::Justification::centredLeft};
const LabelStyle valueStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                            .height = 14.0F,
                            .bold = true,
                            .colour = colours::cream,
                            .justification = juce::Justification::centredRight};
const LabelStyle minimumStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                              .height = 10.0F,
                              .bold = false,
                              .colour = colours::muted,
                              .justification = juce::Justification::centredLeft};
const LabelStyle maximumStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                              .height = 10.0F,
                              .bold = false,
                              .colour = colours::muted,
                              .justification = juce::Justification::centredRight};
} // namespace

ParameterCard::ParameterCard(const juce::String& id, const juce::String& title, const juce::String& minimumText,
                             const juce::String& maximumText)
{
    const juce::String cardId = id + "Card";
    const juce::String valueId = id + "Value";
    setComponentID(cardId);
    slider_.setComponentID(id);
    value_.setComponentID(valueId);

    applyLabelStyle(title_, titleStyle);
    applyLabelStyle(value_, valueStyle);
    applyLabelStyle(minimum_, minimumStyle);
    applyLabelStyle(maximum_, maximumStyle);
    title_.setText(title, juce::dontSendNotification);
    minimum_.setText(minimumText, juce::dontSendNotification);
    maximum_.setText(maximumText, juce::dontSendNotification);

    slider_.setSliderStyle(juce::Slider::LinearHorizontal);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    slider_.setColour(juce::Slider::backgroundColourId, colours::graphite); // the part of the track above the value
    slider_.onValueChange = [this]
    {
        if (onChange_ != nullptr)
        {
            onChange_(slider_.getValue());
        }
    };

    addAndMakeVisible(title_);
    addAndMakeVisible(value_);
    addAndMakeVisible(slider_);
    addAndMakeVisible(minimum_);
    addAndMakeVisible(maximum_);
}

juce::Slider& ParameterCard::slider()
{
    return slider_;
}

void ParameterCard::setValue(double value)
{
    slider_.setValue(value, juce::dontSendNotification);
    const juce::String text = slider_.getTextFromValue(slider_.getValue());
    value_.setText(text, juce::dontSendNotification);
}

void ParameterCard::setOnChange(const std::function<void(double value)>& handler)
{
    onChange_ = handler;
}

void ParameterCard::paint(juce::Graphics& g)
{
    paintPanel(g, getLocalBounds().toFloat(), colours::panel);
}

void ParameterCard::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto top = area.removeFromTop(rowHeight);
    title_.setBounds(top.removeFromLeft(top.getWidth() / 2));
    value_.setBounds(top);
    slider_.setBounds(area.removeFromTop(sliderHeight));
    auto range = area.removeFromTop(rangeHeight);
    minimum_.setBounds(range.removeFromLeft(range.getWidth() / 2));
    maximum_.setBounds(range);
}
} // namespace beatrix
