#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorStyle.h>

namespace beatrix
{
namespace
{
constexpr float cornerSize = 6.0F;
} // namespace

// The font and the ID strings are named instead of temporaries in the calls, so a mutant that drops a temporary's
// construction or destruction cannot hide behind the call it belongs to (ADR-0037).
void applyLabelStyle(juce::Label& label, const LabelStyle& style)
{
    const juce::Font font(
        juce::FontOptions(style.typeface, style.height, style.bold ? juce::Font::bold : juce::Font::plain));
    label.setFont(font);
    label.setColour(juce::Label::textColourId, style.colour);
    label.setJustificationType(style.justification);
    label.setBorderSize({});
}

void setComponentIds(std::initializer_list<std::pair<juce::Component*, const char*>> ids)
{
    for (const auto& [component, id] : ids)
    {
        const juce::String name(id);
        component->setComponentID(name);
    }
}

void paintPanel(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour fill)
{
    g.setColour(fill);
    g.fillRoundedRectangle(bounds, cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(bounds.reduced(0.5F), cornerSize, 1.0F);
}
} // namespace beatrix
