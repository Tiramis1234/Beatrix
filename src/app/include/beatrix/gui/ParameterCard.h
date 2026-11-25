#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace beatrix
{
// One parameter of the instrument editor: its name and formatted value above a horizontal slider, with the ends of
// the range below it.
class ParameterCard final : public juce::Component
{
public:
    using Formatter = std::function<juce::String(double value)>;

    ParameterCard(const juce::String& name, juce::Range<double> range, Formatter format,
                  const juce::String& minimumText, const juce::String& maximumText);

    juce::Slider& slider();
    [[nodiscard]] juce::String valueText() const;

    void setValue(double value); // shows a value from the model; onChange is not called

    using ChangeHandler = std::function<void(double value)>;

    void setChangeHandler(ChangeHandler handler); // called when the user moves the slider

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void showValue();

    Formatter format_;
    ChangeHandler onChange_;
    juce::Label name_;
    juce::Label value_;
    juce::Label minimum_;
    juce::Label maximum_;
    juce::Slider slider_{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};

    JUCE_LEAK_DETECTOR(ParameterCard)
};
} // namespace beatrix
