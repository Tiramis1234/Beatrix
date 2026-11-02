#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/Pattern.h>

#include <utility>

namespace beatrix
{
namespace
{
constexpr int buttonSize = 46;
constexpr float cornerSize = 6.0F;
constexpr int gap = 8;
constexpr int counterWidth = 112;
constexpr float captionHeight = 11.0F;
constexpr float counterHeight = 22.0F;

juce::Path stopIcon()
{
    juce::Path path;
    path.addRectangle(0.0F, 0.0F, 1.0F, 1.0F);
    return path;
}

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
    : document_(document), transport_(transport), stop_("Stop", stopIcon()), play_("Play", playIcon())
{
    stop_.setComponentID("stop");
    stop_.onClick = [this]
    {
        transport_.stop();
        refresh();
    };
    addAndMakeVisible(stop_);

    play_.setComponentID("play");
    play_.onClick = [this]
    {
        transport_.play();
        refresh();
    };
    addAndMakeVisible(play_);

    stepCaption_.setText("STEP", juce::dontSendNotification);
    stepCaption_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, captionHeight, juce::Font::plain));
    stepCaption_.setColour(juce::Label::textColourId, colours::muted);
    addAndMakeVisible(stepCaption_);

    stepCounter_.setComponentID("stepCounter");
    stepCounter_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, counterHeight, juce::Font::bold));
    addAndMakeVisible(stepCounter_);

    refresh();
}

void TransportBar::resized()
{
    auto area = getLocalBounds().reduced(0, (getHeight() - buttonSize) / 2);
    stop_.setBounds(area.removeFromLeft(buttonSize));
    area.removeFromLeft(gap);
    play_.setBounds(area.removeFromLeft(buttonSize));
    area.removeFromLeft(gap * 2);

    auto counter = area.removeFromLeft(counterWidth);
    stepCaption_.setBounds(counter.removeFromTop(counter.getHeight() / 3));
    stepCounter_.setBounds(counter);
}

void TransportBar::timerCallback()
{
    refresh();
}

void TransportBar::refresh()
{
    play_.setToggleState(transport_.isPlaying(), juce::dontSendNotification);

    // Stopped (−1) shows step 1, where playback starts.
    const int step = juce::jmax(transport_.playheadStep(), 0) + 1;
    stepCounter_.setText(juce::String(step).paddedLeft('0', 2) + " / " + juce::String(stepsPerPattern),
                         juce::dontSendNotification);
}
} // namespace beatrix
