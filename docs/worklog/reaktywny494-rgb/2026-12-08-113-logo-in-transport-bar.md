# feat(app): show the logo in the transport bar and as the window icon

- **Date:** 2026-12-08
- **Author:** @reaktywny494-rgb
- **Issue:** #113
- **PR:** #163

## What was done

- Added `assets/images/LogoMark.png`, the logo mark (six bars, the tallest pink) as a 256×256 PNG with a transparent background, rendered from the mark's SVG in the mockup, and embedded it in `beatrix_binary_data`.
- `beatrix::logoImage()` returns the embedded mark.
- The transport bar draws the mark at its left edge; "beatrix" and a separator line follow it when the file name still has its full 160 px, and are hidden in a narrower window.
- The main window, the taskbar and the executable use the mark as their icon.
- ADR-0055 records the asset and the narrow-window priority.

## Interesting code

`src/app/src/TransportBar.cpp` — the word "beatrix" is shown only when the file name keeps its full width beside it, so the default 1024 px window keeps the mark and the file name.

```cpp
// The mark always shows; "beatrix" and its line only once the file name has its full width beside them.
logo_.setBounds(area.removeFromLeft(logoSize).withSizeKeepingCentre(logoSize, logoSize));
const int wordmarkAreaWidth = wordmarkGap + wordmarkWidth + (gap * 2) + separatorWidth;
const bool showWordmark = area.getWidth() - (gap * 2) - controlsWidth >= wordmarkAreaWidth + projectFileNameWidth;
wordmark_.setVisible(showWordmark);
logoSeparator_ = {};
if (showWordmark)
{
    area.removeFromLeft(wordmarkGap);
    wordmark_.setBounds(area.removeFromLeft(wordmarkWidth));
    area.removeFromLeft(gap * 2);
    logoSeparator_ = area.removeFromLeft(separatorWidth).withSizeKeepingCentre(separatorWidth, separatorHeight);
}
```

## Notes

- At 1024 px there is about 90 px left of the controls, too little for the whole logo and the file name; the word appears from a 1243 px wide bar.
- The cream bars are faint on Windows' light title bar at 16 px; a dedicated icon tile would be a follow-up.
