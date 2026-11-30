# fix(app): embedded fonts for defaults, typeface lifetime, smaller minimum size

- **Date:** 2026-10-28
- **Author:** @reaktywny494-rgb
- **Issue:** #70
- **PR:** #71

## What was done

- `BeatrixLookAndFeel::getTypefaceForFont` also matches JUCE's default sans-serif and monospaced font names, so plain `juce::Font` text uses the embedded faces instead of a system font.
- The four typefaces are members of `BeatrixLookAndFeel`, loaded in its constructor, instead of function-local statics. They are released when the look and feel is reset in `Application::shutdown()`, not during static destruction after JUCE has torn down its font backend.
- The minimum window size is 1024×640 instead of 1280×800, as the owner decided.
- The palette test checks `findColour` ids instead of comparing the colour constants with the same literals.

## Interesting code

`src/app/src/BeatrixLookAndFeel.cpp` — JUCE's placeholder font names are mapped to the embedded faces too, otherwise `LookAndFeel_V4` would look them up on the system.

```cpp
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
```

## Notes

These were review points from #68 that were not in the #69 merge.
