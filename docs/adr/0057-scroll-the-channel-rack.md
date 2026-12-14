# ADR-0057: Scrolling the channel rack

- **Status:** Accepted
- **Date:** 2026-12-15
- **Issue:** #171

## Context

The rack shared its height between the rows: `(height − 44 − 28) / channels` per row, with a 28 px footer for the Add channel button ([ADR-0041](0041-add-and-remove-channels-in-the-rack.md)). A short rack squeezed the rows with no lower limit, and a rack too short for the header and footer laid nothing out, so a channel or the button could become unreachable. The issue asks for the rows and the button in a `juce::Viewport` with a vertical scrollbar that appears only when they do not fit, and for the title and step numbers to stay fixed above. #172 (longer patterns) builds on it.

## Decision

- `ChannelRack::rowsViewport()` (component ID `rackRows`) is a `juce::Viewport` under the 44 px header, as wide as the rack. It views `rowsContent_`, a plain component that holds every row's components and the Add channel button. The title, the pattern label and the step numbers stay children of the rack, so they do not scroll.
- A row is never shorter than `minRowHeight` = 28 px. The rows still share the viewport height, `(height − 44 − 28) / channels`, so a rack tall enough keeps exactly the layout it had (the remainder of the division still goes to the footer). Below 28 px per row the content is `rows × 28 + 28` px tall and the viewport scrolls. The main window's minimum size gives the rows 29 px, so the default view has no scrollbar; a test pins that.
- The scrollbar is vertical only (`setScrollBarsShown(true, false)`), is 10 px thick and takes that width from the rows. `resized()` sets the content height first, reads `getMaximumVisibleWidth()` and lays the header out over that width as well, so the step numbers and the pattern label stay over their columns beside the scrollbar. A tall enough rack uses the whole width as before.
- The file drop target stays the rack: `channelAt(y)` adds the scroll position to the height under the header, and the highlight is painted at the scrolled position, clipped to the viewport so it never covers the header.
- The viewport does not ask for keyboard focus (`setWantsKeyboardFocus(false)`), because a `juce::Viewport` scrolls with the arrow keys and #170 needs them for stepping. The mouse wheel scrolls it as usual.
- The tests read the geometry of rows in the rack's coordinates (`getLocalArea`), because the rows' own bounds are now relative to the scrolled content.

## Alternatives Considered

- **Put the header in the viewport too** — simpler, but the step numbers would scroll away, which the issue rules out.
- **Keep the squeezing and scroll only below a larger minimum** — a larger minimum height (for example 36 px) would show a scrollbar at the main window's minimum size with the default eight channels, which makes the default view worse for a small gain in cell height.
- **Reserve the scrollbar width always** — keeps the columns still when the scrollbar appears, but leaves an empty strip at the right edge in the usual case.

## Consequences

- At the main window's minimum size nothing scrolls, so the scrollbar appears only for a rack shorter than `44 + 8 × 28 + 28` = 296 px, for example if a later change lets the user shrink the rack or the window.
- When the scrollbar appears, the columns become 10 px narrower in one step.
- Anything that looks for rack components by ID or counts the rack's children must look into `rowsViewport().getViewedComponent()` for the rows, the number labels and the Add channel button.
