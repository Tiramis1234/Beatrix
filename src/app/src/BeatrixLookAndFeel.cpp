#include <beatrix/gui/BeatrixLookAndFeel.h>

namespace BeatrixBinaryData
{
// Defined by the beatrix_binary_data target, which embeds the font files listed in src/app/CMakeLists.txt.
const char* getNamedResource(const char* resourceNameUTF8, int& dataSizeInBytes);
} // namespace BeatrixBinaryData

namespace beatrix
{
namespace
{
// juceaide turns a file name into a resource name: "SpaceGroteskRegular.ttf" becomes "SpaceGroteskRegular_ttf".
constexpr const char* spaceGroteskRegularResource = "SpaceGroteskRegular_ttf";
constexpr const char* spaceGroteskBoldResource = "SpaceGroteskBold_ttf";
constexpr const char* jetBrainsMonoRegularResource = "JetBrainsMonoRegular_ttf";
constexpr const char* jetBrainsMonoBoldResource = "JetBrainsMonoBold_ttf";

// The faces are embedded in the binary, so the UI does not depend on fonts installed on the machine.
juce::Typeface::Ptr loadTypeface(const char* resourceName)
{
    int size = 0;
    const auto* data = BeatrixBinaryData::getNamedResource(resourceName, size);

    if (data == nullptr || size <= 0)
    {
        return {};
    }

    return juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(size));
}
} // namespace

BeatrixLookAndFeel::BeatrixLookAndFeel()
    : uiRegular_(loadTypeface(spaceGroteskRegularResource)), uiBold_(loadTypeface(spaceGroteskBoldResource)),
      monoRegular_(loadTypeface(jetBrainsMonoRegularResource)), monoBold_(loadTypeface(jetBrainsMonoBoldResource))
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
    // Plain Font / FontOptions text carries the placeholder names, which must resolve to the embedded faces
    // as well; otherwise LookAndFeel_V4 looks the font up on the system.
    const auto name = font.getTypefaceName();

    if (name == juce::Font::getDefaultSansSerifFontName() || name.equalsIgnoreCase(uiFontName))
    {
        return font.isBold() ? uiBold_ : uiRegular_;
    }

    if (name == juce::Font::getDefaultMonospacedFontName() || name.equalsIgnoreCase(monoFontName))
    {
        return font.isBold() ? monoBold_ : monoRegular_;
    }

    return juce::LookAndFeel_V4::getTypefaceForFont(font);
}
} // namespace beatrix
