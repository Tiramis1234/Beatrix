#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ParameterCard.h>

namespace beatrix
{
namespace
{
constexpr float cornerSize = 6.0F;
constexpr int padding = 16;
constexpr int rowHeight = 20;
constexpr int sliderHeight = 24;
constexpr int rangeHeight = 16;
constexpr float titleFontHeight = 14.0F;
constexpr float valueFontHeight = 14.0F;
constexpr float rangeFontHeight = 10.0F;

void setUp(juce::Label& label, const juce::String& text, const juce::FontOptions& font, juce::Colour colour,
           juce::Justification justification)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(font);
    label.setColour(juce::Label::textColourId, colour);
    label.setJustificationType(justification);
    label.setBorderSize({});
}
} // namespace

ParameterCard::ParameterCard(const juce::String& id, const juce::String& title, const juce::String& minimumText,
                             const juce::String& maximumText)
{
    setComponentID(id + "Card");
    setUp(title_, title, juce::FontOptions(BeatrixLookAndFeel::uiFontName, titleFontHeight, juce::Font::plain),
          colours::cream, juce::Justification::centredLeft);
    setUp(value_, {}, juce::FontOptions(BeatrixLookAndFeel::monoFontName, valueFontHeight, juce::Font::bold),
          colours::cream, juce::Justification::centredRight);
    value_.setComponentID(id + "Value");
    const juce::FontOptions rangeFont(BeatrixLookAndFeel::monoFontName, rangeFontHeight, juce::Font::plain);
    setUp(minimum_, minimumText, rangeFont, colours::muted, juce::Justification::centredLeft);
    setUp(maximum_, maximumText, rangeFont, colours::muted, juce::Justification::centredRight);

    slider_.setComponentID(id);
    slider_.setSliderStyle(juce::Slider::LinearHorizontal);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    slider_.setColour(juce::Slider::backgroundColourId, colours::graphite); // the part of the track above the value
    slider_.onValueChange = [this]
    {
        showValue();
        if (onChange != nullptr)
        {
            onChange(slider_.getValue());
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
    showValue();
}

void ParameterCard::showValue()
{
    value_.setText(slider_.getTextFromValue(slider_.getValue()), juce::dontSendNotification);
}

void ParameterCard::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(colours::panel);
    g.fillRoundedRectangle(bounds, cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(bounds.reduced(0.5F), cornerSize, 1.0F);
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
