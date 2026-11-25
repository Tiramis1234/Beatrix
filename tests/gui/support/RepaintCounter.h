#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix::test
{
// Counts repaint requests through a cached image. The component owns the image, so this object is never deleted here.
struct RepaintCounter final : juce::CachedComponentImage
{
    explicit RepaintCounter(int& repaints) : repaints_(&repaints)
    {
    }

    void paint(juce::Graphics& /*g*/) override
    {
    }

    bool invalidateAll() override
    {
        ++(*repaints_);
        return true;
    }

    bool invalidate(const juce::Rectangle<int>& /*area*/) override
    {
        ++(*repaints_);
        return true;
    }

    void releaseResources() override
    {
    }

    int* repaints_;
};

// Installing a cached image repaints the component once, so the counter starts from zero afterwards.
inline void countRepaints(juce::Component& component, int& repaints)
{
    component.setCachedComponentImage(new RepaintCounter(repaints));
    repaints = 0;
}
} // namespace beatrix::test
