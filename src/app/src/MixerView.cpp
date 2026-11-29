#include <beatrix/gui/MixerView.h>

#include <cstddef>

namespace beatrix
{
namespace
{
constexpr int padding = 14;
constexpr int gap = 10;
} // namespace

MixerView::MixerView(ProjectDocument& document) : document_(document)
{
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

void MixerView::setLevelMonitor(LevelMonitor& monitor)
{
    levelMonitor_ = &monitor;
    monitor.addListener(this);
}

void MixerView::resized()
{
    auto area = getLocalBounds().reduced(padding);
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
