# ADR-0055: The embedded logo mark

- **Status:** Accepted
- **Date:** 2026-12-08
- **Issue:** #113

## Context

The mockup in [docs/ui](../ui/README.md) puts the Beatrix logo at the left edge of the transport bar and uses the mark (six bars, the tallest pink) as the app icon. The app showed neither: the window had JUCE's default icon and the transport bar started with the file name. Assets the app ships live in `assets/` and are embedded through `beatrix_binary_data` ([ADR-0013](0013-embedded-fonts-and-look-and-feel.md)); `docs/` holds only screenshots of the mockup.

## Decision

- `assets/images/LogoMark.png` is the mark alone: 256×256, transparent background, cream bars and the pink accent bar, rasterised from the mark's SVG in `docs/ui/source/transport.dc.html`. It is added to `beatrix_binary_data` next to the fonts.
- `beatrix::logoImage()` (`beatrix/gui/Logo.h`) returns it through `juce::ImageCache`, so the PNG is decoded once. Like `BeatrixLookAndFeel.cpp`, `Logo.cpp` declares `BeatrixBinaryData::getNamedResource` itself instead of including the generated `BinaryData.h`, which clang-tidy in CI cannot find without a build.
- `TransportBar` shows the mark in a `juce::ImageComponent` (component ID `logo`), 30 px square and vertically centred at the left edge, followed by the project file name. The file name keeps taking only the width the controls leave, so at the minimum window width (1024 px) it is shortened.
- `MainWindow` sets the mark as its icon (`setIcon`), which Windows shows in the title bar and the taskbar. `juce_add_gui_app` gets the same PNG as `ICON_BIG` and `ICON_SMALL`, the icon of the executable.
- Only the mark is drawn; the "beatrix" wordmark and separator line of the mockup are left out.

## Alternatives Considered

- **Embedding `docs/ui/logo.png`** — it is a screenshot of the whole logo sheet, not the mark, and `docs/` is not shipped.
- **Drawing the bars with `juce::Graphics` in code** — no asset for the executable icon, which `juce_add_gui_app` takes as a file, and the geometry would live twice.
- **Embedding the SVG and rendering it with `juce::Drawable`** — sharper at large sizes, but the executable icon still needs a raster file and the app never draws the mark larger than 30 px.
- **Mark plus wordmark in the transport bar** — closer to the mockup, but at 1024 px the file name would have almost no room; the window title already says Beatrix.

## Consequences

- The app is recognisable in the transport bar, the title bar and the taskbar.
- On a light title bar the cream bars are faint at 16 px, so mostly the pink bar shows. A dedicated icon on a tile, as the mockup's "app icon", would need its own asset.
- The file name has 46 px less than before: it gets its full 160 px from a 1140 px wide window, and "untitled.btx" is shortened at the 1024 px minimum.
