# feat(app): scroll the channel rack when rows do not fit

- **Date:** 2026-12-15
- **Author:** @spyoox
- **Issue:** #171
- **PR:** #185

## What was done

- The channel rows and the `+ Add channel` button now sit in a `juce::Viewport` (`ChannelRack::rowsViewport()`, component ID `rackRows`) under the 44 px header.
- A row is never shorter than 28 px; a rack that cannot give every row that scrolls, with a vertical scrollbar that only appears then. A tall enough rack, including the main window at its minimum size, keeps the layout it had.
- The title and the step numbers stay fixed, and the step numbers stay over their columns beside the scrollbar.
- A file dragged or dropped on a scrolled row targets that row, and the drop highlight follows the scroll position without covering the header.
- Added ADR-0057 and 18 tests in `ChannelRackScrollTests.cpp`; the existing rack tests now read the cells in the rack's coordinates.

## Interesting code

`src/app/src/ChannelRack.cpp` — the scrollbar takes width from the rows, so the header is laid out over the width the viewport leaves and the step numbers stay over their columns.

```cpp
auto contentWidth = getWidth();
if (height > 0)
{
    rowsContent_.setSize(contentWidth, contentHeight());
    contentWidth = rowsViewport_.getMaximumVisibleWidth();
    rowsContent_.setSize(contentWidth, contentHeight());
}

auto stepsArea = juce::Rectangle<int>(0, 0, contentWidth, getHeight()).reduced(sidePadding, 0);
```

## Notes

- `juce::Viewport::isVerticalScrollBarShown()` only says the scrollbar is allowed to appear; the tests read `getVerticalScrollBar().isVisible()`. My first version of the "no scrollbar" tests failed for that reason.
- `Component::findChildWithID` looks at direct children only, so the tests find the row components in the viewport's content.
- At the main window's minimum size the rows get 29 px, so the default view does not scroll; the scrollbar appears for a rack shorter than 296 px.