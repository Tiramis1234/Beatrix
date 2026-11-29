#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/LevelMeter.h>

#include <cstddef>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int barGap = 2;
constexpr int lampSize = 10;
constexpr int lampGap = 6;

float positionOf(float peak)
{
    const float decibels = juce::Decibels::gainToDecibels(peak, LevelMeter::floorDb);
    return juce::jlimit(0.0F, 1.0F, (decibels - LevelMeter::floorDb) / -LevelMeter::floorDb);
}
} // namespace

LevelMeter::ClipLamp::ClipLamp() : juce::Button("clip")
{
    setComponentID("clip");
}

void LevelMeter::ClipLamp::paintButton(juce::Graphics& g, bool /*highlighted*/, bool /*down*/)
{
    g.setColour(getToggleState() ? colours::accent : colours::line);
    g.fillEllipse(getLocalBounds().toFloat());
}

LevelMeter::LevelMeter(Orientation orientation, juce::Colour barColour)
    : orientation_(orientation), barColour_(barColour)
{
    lamp_.setVisible(false);
    lamp_.onClick = [this]
    {
        setClipped(false);
        if (clipResetHandler_)
        {
            clipResetHandler_();
        }
    };
    addChildComponent(lamp_);
}

void LevelMeter::setPeak(const StereoPeak& peak)
{
    levels_[0] = juce::jmax(positionOf(peak.left), levels_[0] - decayPerPoll);
    levels_[1] = juce::jmax(positionOf(peak.right), levels_[1] - decayPerPoll);
    repaint();
}

float LevelMeter::level(int channel) const
{
    return levels_.at(static_cast<std::size_t>(channel));
}

juce::Rectangle<int> LevelMeter::barBounds(int channel) const
{
    return bars_.at(static_cast<std::size_t>(channel));
}

void LevelMeter::showClipIndicator(bool show)
{
    lamp_.setVisible(show);
    resized();
}

void LevelMeter::setClipped(bool isClipped)
{
    lamp_.setToggleState(isClipped, juce::dontSendNotification);
}

bool LevelMeter::clipped() const
{
    return lamp_.getToggleState();
}

void LevelMeter::setClipResetHandler(std::function<void()> handler)
{
    clipResetHandler_ = std::move(handler);
}

void LevelMeter::paint(juce::Graphics& g)
{
    for (int channel = 0; channel < 2; ++channel)
    {
        auto bar = barBounds(channel);
        g.setColour(colours::graphite);
        g.fillRect(bar);

        const float level = levels_.at(static_cast<std::size_t>(channel));
        g.setColour(barColour_);
        if (isVertical())
        {
            g.fillRect(bar.removeFromBottom(juce::roundToInt(static_cast<float>(bar.getHeight()) * level)));
        }
        else
        {
            g.fillRect(bar.removeFromLeft(juce::roundToInt(static_cast<float>(bar.getWidth()) * level)));
        }
    }
}

void LevelMeter::resized()
{
    auto area = getLocalBounds();
    if (isVertical())
    {
        if (lamp_.isVisible())
        {
            lamp_.setBounds(area.removeFromTop(lampSize).withSizeKeepingCentre(lampSize, lampSize));
            area.removeFromTop(lampGap);
        }
        const int width = (area.getWidth() - barGap) / 2;
        bars_[0] = area.removeFromLeft(width);
        area.removeFromLeft(barGap);
        bars_[1] = area.removeFromLeft(width);
        return;
    }

    if (lamp_.isVisible())
    {
        lamp_.setBounds(area.removeFromRight(lampSize).withSizeKeepingCentre(lampSize, lampSize));
        area.removeFromRight(lampGap);
    }
    const int height = (area.getHeight() - barGap) / 2;
    bars_[0] = area.removeFromTop(height);
    area.removeFromTop(barGap);
    bars_[1] = area.removeFromTop(height);
}

bool LevelMeter::isVertical() const
{
    return orientation_ == Orientation::vertical;
}
} // namespace beatrix
