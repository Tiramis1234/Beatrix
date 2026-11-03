#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/StepCell.h>

namespace beatrix
{
namespace
{
constexpr int stepsPerGroup = 4;
constexpr float cornerSize = 5.0F;
} // namespace

StepCell::StepCell(int step) : juce::Button("step"), step_(step)
{
}

void StepCell::setStepOn(bool on)
{
    if (stepOn == on)
    {
        return;
    }

    stepOn = on;
    repaint();
}

bool StepCell::isStepOn() const
{
    return stepOn;
}

void StepCell::paintButton(juce::Graphics& g, bool /*highlighted*/, bool /*down*/)
{
    g.setColour(isStepOn() ? colours::accent : inactiveColour());
    g.fillRoundedRectangle(getLocalBounds().toFloat(), cornerSize);
}

juce::Colour StepCell::inactiveColour() const
{
    // The groups of four alternate, so the beats of the bar stay visible.
    return ((step_ / stepsPerGroup) % 2) == 0 ? colours::line : colours::panel;
}
} // namespace beatrix
