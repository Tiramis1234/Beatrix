# ADR-0055: The embedded logo mark in the transport bar and as the app icon

- **Status:** Accepted
- **Date:** 2026-12-08
- **Issue:** #113

## Context

The mockup puts the Beatrix logo at the left edge of the transport bar and uses the mark (six bars, the tallest one pink) as the app icon in the title bar and the taskbar ([docs/ui/README.md](../ui/README.md#logo)). Until now the logo lived only as screenshots in `docs/ui/`, which are documentation, not build inputs. The window starts at its minimum width of 1024 px, where the transport bar has about 90 px left of the controls: not enough for the mark, the word "beatrix", the separator line and the full 160 px file name.

## Decision

- We will keep the mark as `assets/images/LogoMark.png`, a 256×256 PNG with a transparent background rendered from the mark's SVG geometry in `docs/ui/source/transport.dc.html`, and embed it with the fonts in `beatrix_binary_data` (ADR-0013).
- `beatrix::logoImage()` (`beatrix/gui/Logo.h`) returns the decoded mark through `juce::ImageCache`, so it is decoded once.
- The transport bar shows the mark (30 px) at its left edge. The word "beatrix" (Space Grotesk Bold 21 px, cream) and a 28 px separator line follow it only when the file name still gets its full width; in a narrower window they are hidden and the file name gets what the controls leave.
- The main window sets the mark as its icon (`DocumentWindow::setIcon`), and `juce_add_gui_app` uses the same PNG as `ICON_BIG` and `ICON_SMALL` for the executable's icon.

## Alternatives Considered

- **Draw the bars as a `juce::Path` in code** — no asset, sharp at any size, but the window and executable icons need an image file anyway, and two copies of the geometry could drift apart.
- **Embed the SVG and render it with `juce::Drawable`** — one vector source, but `ICON_BIG` and the contract take an image, and SVG parsing adds work at startup for a fixed-size mark.
- **Always show the whole logo** — matches the mockup at every width, but hides the file name completely at the default 1024 px window.
- **A separate icon tile (pink rounded square) for the window and taskbar** — closer to the mockup's app icon, but a second asset; left for later if the plain mark proves hard to see.

## Consequences

- The binary grows by about 2 kB.
- The cream bars of the plain mark are faint on a light title bar, where mostly the pink bar shows; a dedicated icon tile would need a new asset and a second image function.
- Changing the mark means re-rendering `LogoMark.png` from the mockup geometry; the transport bar, the window icon and the executable icon follow from the one file.
