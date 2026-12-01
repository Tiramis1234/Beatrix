#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MixerView.h>

#include <cstddef>

namespace beatrix
{
namespace
{
constexpr int padding = 14;
constexpr int gap = 10;
constexpr int titleHeight = 36; // the mockup's title row
constexpr float titleFontHeight = 14.0F;
} // namespace

MixerView::MixerView(ProjectDocument& document) : document_(document)
{
    // Named, not temporaries, so the setter lines hold no temporary destructor for Mull to remove instead of the call.
    const juce::String titleId("mixerTitle");
    const juce::String titleText("Mixer");
    const juce::Font titleFont(juce::FontOptions(BeatrixLookAndFeel::uiFontName, titleFontHeight, juce::Font::bold));
    title_.setComponentID(titleId);
    title_.setText(titleText, juce::dontSendNotification);
    title_.setFont(titleFont);
    title_.setColour(juce::Label::textColourId, colours::cream);
    title_.setJustificationType(juce::Justification::centredLeft);
    title_.setBorderSize({});
    addAndMakeVisible(title_);

    rebuildStrips(document_.project());
    document_.addListener(this);
}

MixerView::~MixerView()
{
    document_.removeListener(this);
    if (levelMonitor_ != nullptr)
    {
        levelMonitor_->removeListener(this);
    }
}

int MixerView::stripCount() const
{
    return static_cast<int>(strips_.size());
}

MixerStrip& MixerView::strip(int index)
{
    return *strips_.at(static_cast<std::size_t>(index));
}

const juce::Label& MixerView::title() const
{
    return title_;
}

void MixerView::setLevelMonitor(LevelMonitor& monitor)
{
    levelMonitor_ = &monitor;
    monitor.addListener(this);
}

void MixerView::resized()
{
    auto area = getLocalBounds().withTrimmedLeft(padding).withTrimmedRight(padding);
    title_.setBounds(area.removeFromTop(titleHeight));
    area.removeFromBottom(padding);
    const auto count = stripCount();
    const auto stripWidth = (area.getWidth() - (gap * (count - 1))) / count;

    for (const auto& strip : strips_)
    {
        strip->setBounds(area.removeFromLeft(stripWidth));
        area.removeFromLeft(gap);
    }
}

void MixerView::projectChanged(const Project& project)
{
    if (project.channelCount() + 1 != stripCount())
    {
        rebuildStrips(project);
        return;
    }

    for (const auto& strip : strips_)
    {
        strip->refresh(project);
    }
}

void MixerView::levelsChanged(const Levels& levels)
{
    // The channel strips come first and the master last, so strip n shows the peak of channel n.
    const int channels = stripCount() - 1;
    for (int channel = 0; channel < channels; ++channel)
    {
        strip(channel).levelMeter().setPeak(levels.tracks.at(static_cast<std::size_t>(channel)));
    }
    auto& master = strip(channels).levelMeter();
    master.setPeak(levels.master);
    master.setClipped(levels.masterClipped);
}

void MixerView::rebuildStrips(const Project& project)
{
    strips_.clear();
    for (int index = 0; index < project.channelCount(); ++index)
    {
        strips_.push_back(std::make_unique<MixerStrip>(document_, index));
    }
    strips_.push_back(std::make_unique<MixerStrip>(document_, MixerStrip::masterIndex));
    strips_.back()->levelMeter().setClipResetHandler(
        [this]
        {
            if (levelMonitor_ != nullptr)
            {
                levelMonitor_->resetMasterClip();
            }
        });

    for (const auto& strip : strips_)
    {
        strip->refresh(project);
        addAndMakeVisible(*strip);
    }
    resized();
}
} // namespace beatrix
