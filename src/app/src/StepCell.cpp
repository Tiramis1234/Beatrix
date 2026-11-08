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
    setToggleable(true);
    setWantsKeyboardFocus(false); // Enter must not toggle a cell that a click left focused
}

void StepCell::setStepOn(bool on)
{
    setToggleState(on, juce::dontSendNotification);
}

bool StepCell::isStepOn() const
{
    return getToggleState();
}

void StepCell::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    auto background = isStepOn() ? colours::accent : inactiveColour();
    if (highlighted || down)
    {
        background = background.brighter(0.1F);
    }

    g.setColour(background);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), cornerSize);
}

juce::Colour StepCell::inactiveColour() const
{
    // The groups of four alternate, so the beats of the bar stay visible.
    return ((step_ / stepsPerGroup) % 2) == 0 ? colours::line : colours::panel;
}
} // namespace beatrix
