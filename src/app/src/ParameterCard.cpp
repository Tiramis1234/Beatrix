#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ParameterCard.h>

#include <utility>

namespace beatrix
{
namespace
{
constexpr int padding = 16;
constexpr int titleHeight = 24;
constexpr int sliderHeight = 24;
constexpr int rangeHeight = 16;
constexpr float titleFontHeight = 15.0F;
constexpr float rangeFontHeight = 10.0F;
constexpr float cornerSize = 6.0F;

void style(juce::Label& label, const juce::String& id, const juce::FontOptions& font, juce::Colour colour,
           juce::Justification justification)
{
    label.setComponentID(id);
    label.setFont(font);
    label.setColour(juce::Label::textColourId, colour);
    label.setJustificationType(justification);
    label.setBorderSize({});
}
} // namespace

ParameterCard::ParameterCard(const juce::String& name, juce::Range<double> range, Formatter format,
                             const juce::String& minimumText, const juce::String& maximumText)
    : format_(std::move(format))
{
    const juce::FontOptions title(BeatrixLookAndFeel::uiFontName, titleFontHeight, juce::Font::plain);
    const juce::FontOptions value(BeatrixLookAndFeel::monoFontName, titleFontHeight, juce::Font::plain);
    const juce::FontOptions small(BeatrixLookAndFeel::monoFontName, rangeFontHeight, juce::Font::plain);
    style(name_, "name", title, colours::cream, juce::Justification::centredLeft);
    style(value_, "value", value, colours::cream, juce::Justification::centredRight);
    style(minimum_, "minimum", small, colours::muted, juce::Justification::centredLeft);
    style(maximum_, "maximum", small, colours::muted, juce::Justification::centredRight);
    name_.setText(name, juce::dontSendNotification);
    minimum_.setText(minimumText, juce::dontSendNotification);
    maximum_.setText(maximumText, juce::dontSendNotification);

    slider_.setRange(range, 0.0);
    slider_.setColour(juce::Slider::trackColourId, colours::muted);
    slider_.setColour(juce::Slider::backgroundColourId, colours::graphite);
    slider_.setColour(juce::Slider::thumbColourId, colours::cream);
    slider_.onValueChange = [this]
    {
        showValue();
        if (onChange)
        {
            onChange(slider_.getValue());
        }
    };
    showValue();

    for (auto* child : {static_cast<juce::Component*>(&name_), static_cast<juce::Component*>(&value_),
                        static_cast<juce::Component*>(&minimum_), static_cast<juce::Component*>(&maximum_),
                        static_cast<juce::Component*>(&slider_)})
    {
        addAndMakeVisible(child);
    }
}

juce::Slider& ParameterCard::slider()
{
    return slider_;
}

juce::String ParameterCard::valueText() const
{
    return value_.getText();
}

void ParameterCard::setValue(double value)
{
    slider_.setValue(value, juce::dontSendNotification);
    showValue();
}

void ParameterCard::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5F);
    g.setColour(colours::panel);
    g.fillRoundedRectangle(bounds, cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(bounds, cornerSize, 1.0F);
}

void ParameterCard::resized()
{
    auto area = getLocalBounds().reduced(padding, padding / 2);
    auto title = area.removeFromTop(titleHeight);
    name_.setBounds(title.removeFromLeft(title.getWidth() / 2));
    value_.setBounds(title);
    slider_.setBounds(area.removeFromTop(sliderHeight));
    auto range = area.removeFromTop(rangeHeight);
    minimum_.setBounds(range.removeFromLeft(range.getWidth() / 2));
    maximum_.setBounds(range);
}

void ParameterCard::showValue()
{
    value_.setText(format_(slider_.getValue()), juce::dontSendNotification);
}
} // namespace beatrix
