#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/StepCell.h>

namespace beatrix
{
namespace
{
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

void StepCell::setPlayhead(bool playing)
{
    if (playing == playhead_)
    {
        return;
    }
    playhead_ = playing;
    repaint();
}

bool StepCell::isPlayhead() const
{
    return playhead_;
}

void StepCell::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    auto background = backgroundColour();
    if (highlighted || down)
    {
        background = background.brighter(0.1F);
    }

    g.setColour(background);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), cornerSize);
}

juce::Colour StepCell::backgroundColour() const
{
    // The playing column has its own pair of colours, so the whole column stands out while the transport runs.
    if (isStepOn())
    {
        return isPlayhead() ? colours::accentPlaying : colours::accent;
    }
    return isPlayhead() ? colours::linePlaying : inactiveColour();
}

juce::Colour StepCell::inactiveColour() const
{
    // The groups of four alternate, so the beats of the bar stay visible.
    return ((step_ / stepsPerGroup) % 2) == 0 ? colours::line : colours::panel;
}
} // namespace beatrix
