#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace beatrix
{
// One parameter of an instrument editor: a panel with its name, its value and a horizontal slider over its range, with
// the ends of the range written below. The slider has the given component ID, the value label the ID plus "Value" and
// the card the ID plus "Card".
class ParameterCard final : public juce::Component
{
public:
    static constexpr int preferredHeight = 96;

    ParameterCard(const juce::String& id, const juce::String& title, const juce::String& minimumText,
                  const juce::String& maximumText);

    juce::Slider& slider();      // set its range and textFromValueFunction before the first setValue()
    void setValue(double value); // moves the slider and shows the value, without calling the change handler

    // Called with the value whenever the user moves the slider. The value label follows setValue() only, so the owner
    // shows the stored value once it has written it.
    void setOnChange(const std::function<void(double value)>& handler);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::Label title_;
    juce::Label value_;
    juce::Slider slider_;
    juce::Label minimum_;
    juce::Label maximum_;
    std::function<void(double value)> onChange_;

    JUCE_LEAK_DETECTOR(ParameterCard)
};
} // namespace beatrix
