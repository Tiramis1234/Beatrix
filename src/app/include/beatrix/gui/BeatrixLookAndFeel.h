#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class BeatrixLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    BeatrixLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& font) override;

    static constexpr const char* uiFontName = "Space Grotesk";
    static constexpr const char* monoFontName = "JetBrains Mono";

private:
    // Owned here, so the typefaces are released when Application::shutdown() resets the look and feel,
    // not during static destruction after JUCE has torn down its font backend.
    juce::Typeface::Ptr uiRegular_;
    juce::Typeface::Ptr uiBold_;
    juce::Typeface::Ptr monoRegular_;
    juce::Typeface::Ptr monoBold_;

    JUCE_LEAK_DETECTOR(BeatrixLookAndFeel)
};

namespace colours
{
inline const juce::Colour graphite{0xff1c1b1a};
inline const juce::Colour panel{0xff242321};
inline const juce::Colour line{0xff3a3734};
inline const juce::Colour cream{0xffece8e3};
inline const juce::Colour muted{0xff9a948c};
inline const juce::Colour accent{0xffe8457c};
} // namespace colours
} // namespace beatrix
