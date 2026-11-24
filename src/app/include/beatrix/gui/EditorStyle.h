#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <initializer_list>
#include <utility>

namespace beatrix
{
// How a label of the instrument editor looks.
struct LabelStyle
{
    const char* typeface;
    float height;
    bool bold;
    juce::Colour colour;
    juce::Justification justification;
};

// Sets the label's font, text colour and alignment, and removes its border so the text uses all of its bounds.
void applyLabelStyle(juce::Label& label, const LabelStyle& style);

// Gives each component its component ID, which the GUI tests find it by.
void setComponentIds(std::initializer_list<std::pair<juce::Component*, const char*>> ids);

// A rounded panel in the fill colour with a colours::line outline, as the cards, the views and the file box are drawn.
void paintPanel(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour fill);
} // namespace beatrix
