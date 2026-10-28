# ADR-0013: Embedded fonts and a single Beatrix look and feel

- **Status:** Accepted
- **Date:** 2026-10-28
- **Issue:** #28

## Context

The UI mockup fixes the palette and the typefaces: Space Grotesk for UI text and JetBrains Mono for values and labels ([docs/ui/README.md](../ui/README.md)). Relying on installed system fonts would make the window look different on every machine and would break the monospace alignment of step numbers and slider values. Styling each component on its own would also scatter the palette across the GUI code.

The project targets Windows primarily and Linux for development, and the GUI library is covered by component tests (ADR-0011), so the fonts must load without any system setup and the look and feel must be inspectable from a test.

## Decision

- We will commit the two font families as static `.ttf` files in `assets/fonts/` together with their SIL Open Font License files, and embed them in the binary with `juce_add_binary_data` (`BeatrixBinaryData`).
- We will provide `beatrix::BeatrixLookAndFeel`, a `juce::LookAndFeel_V4` subclass that returns the embedded Space Grotesk and JetBrains Mono faces from `getTypefaceForFont` and sets the mockup colours through `setColour`.
- The application sets one instance of `BeatrixLookAndFeel` as the default look and feel at startup and clears it on shutdown.

## Alternatives Considered

- **System fonts only** — no licence files and no binary size, but the mockup look depends on what each machine has installed, and the mono font used for numbers is not guaranteed to exist.
- **Variable fonts** — one file per family instead of a static face per weight, but JUCE selects weights by typeface name, so the static Regular and Bold faces map directly onto `Font::isBold()`.
- **Colours as global constants only** — no `setColour` wiring, which would leave every component inheriting JUCE's default palette and silently ignore the mockup.

## Consequences

- The binary grows by about 780 kB of font data; the look is identical on every machine and in tests.
- Adding a weight (for example Medium) means adding the file to `assets/fonts/`, to the `juce_add_binary_data` sources, and to `getTypefaceForFont`.
- Font licences must travel with the repository; a new font requires its OFL file next to it.
- Components that want the mono face have to ask for it by name (`BeatrixLookAndFeel::monoFontName`).
