#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/TransportBar.h>

#include <utility>

namespace beatrix
{
namespace
{
constexpr int buttonSize = 46;
constexpr float cornerSize = 6.0F;

juce::Path playIcon()
{
    juce::Path path;
    path.addTriangle(0.0F, 0.0F, 0.0F, 1.0F, 0.87F, 0.5F);
    return path;
}
} // namespace

TransportBar::IconButton::IconButton(const juce::String& name, juce::Path icon)
    : juce::Button(name), icon_(std::move(icon))
{
}

void TransportBar::IconButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    const auto bounds = getLocalBounds().toFloat();
    auto background = getToggleState() ? colours::accent : colours::panel;
    if (highlighted || down)
    {
        background = background.brighter(0.1F);
    }
    g.setColour(background);
    g.fillRoundedRectangle(bounds, cornerSize);

    const auto iconArea = bounds.withSizeKeepingCentre(bounds.getWidth() * 0.32F, bounds.getHeight() * 0.32F);
    g.setColour(colours::cream);
    g.fillPath(icon_, icon_.getTransformToScaleToFit(iconArea, true));
}

TransportBar::TransportBar(ProjectDocument& document, Transport& transport)
    : document_(document), transport_(transport), play_("Play", playIcon())
{
    play_.setComponentID("play");
    play_.onClick = [this]
    {
        transport_.play();
        refresh();
    };
    addAndMakeVisible(play_);

    refresh();
}

void TransportBar::resized()
{
    auto area = getLocalBounds().reduced(0, (getHeight() - buttonSize) / 2);
    play_.setBounds(area.removeFromLeft(buttonSize));
}

void TransportBar::timerCallback()
{
    refresh();
}

void TransportBar::refresh()
{
    play_.setToggleState(transport_.isPlaying(), juce::dontSendNotification);
}
} // namespace beatrix
