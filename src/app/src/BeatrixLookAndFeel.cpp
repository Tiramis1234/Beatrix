#include <beatrix/gui/BeatrixLookAndFeel.h>

#include "BinaryData.h"

namespace beatrix
{
namespace
{
// The faces are embedded in the binary from assets/fonts, so the UI does not depend on installed system fonts.
juce::Typeface::Ptr makeTypeface(const void* data, int size)
{
    return juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(size));
}

const juce::Typeface::Ptr& uiRegular()
{
    static const juce::Typeface::Ptr typeface =
        makeTypeface(BeatrixBinaryData::SpaceGroteskRegular_ttf, BeatrixBinaryData::SpaceGroteskRegular_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& uiBold()
{
    static const juce::Typeface::Ptr typeface =
        makeTypeface(BeatrixBinaryData::SpaceGroteskBold_ttf, BeatrixBinaryData::SpaceGroteskBold_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& monoRegular()
{
    static const juce::Typeface::Ptr typeface =
        makeTypeface(BeatrixBinaryData::JetBrainsMonoRegular_ttf, BeatrixBinaryData::JetBrainsMonoRegular_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& monoBold()
{
    static const juce::Typeface::Ptr typeface =
        makeTypeface(BeatrixBinaryData::JetBrainsMonoBold_ttf, BeatrixBinaryData::JetBrainsMonoBold_ttfSize);
    return typeface;
}
} // namespace

BeatrixLookAndFeel::BeatrixLookAndFeel()
{
    setDefaultSansSerifTypefaceName(uiFontName);

    setColour(juce::ResizableWindow::backgroundColourId, colours::graphite);
    setColour(juce::DocumentWindow::textColourId, colours::cream);
    setColour(juce::Label::textColourId, colours::cream);
    setColour(juce::TextButton::buttonColourId, colours::panel);
    setColour(juce::TextButton::buttonOnColourId, colours::accent);
    setColour(juce::TextButton::textColourOffId, colours::cream);
    setColour(juce::TextButton::textColourOnId, colours::graphite);
    setColour(juce::TextEditor::backgroundColourId, colours::panel);
    setColour(juce::TextEditor::textColourId, colours::cream);
    setColour(juce::TextEditor::outlineColourId, colours::line);
    setColour(juce::TextEditor::highlightColourId, colours::accent);
    setColour(juce::ComboBox::backgroundColourId, colours::panel);
    setColour(juce::ComboBox::textColourId, colours::cream);
    setColour(juce::ComboBox::outlineColourId, colours::line);
    setColour(juce::PopupMenu::backgroundColourId, colours::panel);
    setColour(juce::PopupMenu::textColourId, colours::cream);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colours::accent);
    setColour(juce::Slider::thumbColourId, colours::cream);
    setColour(juce::Slider::trackColourId, colours::line);
}

juce::Typeface::Ptr BeatrixLookAndFeel::getTypefaceForFont(const juce::Font& font)
{
    const auto name = font.getTypefaceName();

    if (name.equalsIgnoreCase(uiFontName))
    {
        return font.isBold() ? uiBold() : uiRegular();
    }

    if (name.equalsIgnoreCase(monoFontName))
    {
        return font.isBold() ? monoBold() : monoRegular();
    }

    return juce::LookAndFeel_V4::getTypefaceForFont(font);
}
} // namespace beatrix
