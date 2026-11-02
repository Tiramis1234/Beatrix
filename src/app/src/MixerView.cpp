#include <beatrix/gui/MixerView.h>

namespace beatrix
{
namespace
{
constexpr int padding = 14;
constexpr int gap = 10;
} // namespace

MixerView::MixerView(ProjectDocument& document)
{
    const auto& project = document.project();
    for (int index = 0; index < project.channelCount(); ++index)
    {
        strips_.push_back(std::make_unique<MixerStrip>(document, index));
    }
    strips_.push_back(std::make_unique<MixerStrip>(document, MixerStrip::masterIndex));

    for (const auto& strip : strips_)
    {
        strip->refresh(project);
        addAndMakeVisible(*strip);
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
} // namespace beatrix
