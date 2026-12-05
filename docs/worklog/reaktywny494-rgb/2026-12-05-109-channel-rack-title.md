# feat(app): add the channel rack title and pattern label

- **Date:** 2026-12-05
- **Author:** @reaktywny494-rgb
- **Issue:** #109
- **PR:** #148

## What was done

- `ChannelRack` shows a `Channel rack` title above the label column, in the UI font (bold, 14 px) and `colours::cream`, as in the mockup.
- A right-aligned pattern label `Pattern 1 · 1/16 · N / 8 channels` in the mono font (11 px, `colours::muted`) shows the channel count and follows every document change, so adding, removing or replacing channels updates it.
- Both fit in the existing 44 px header: the title and the pattern label share its upper half, on one line, and the step numbers take its lower half, so the pinned grid geometry is unchanged.
- `ChannelRack::title()` and `ChannelRack::patternLabel()` expose the labels (component IDs `rackTitle` and `patternLabel`) for GUI tests.

## Interesting code

`src/app/src/ChannelRack.cpp` — the header is split in two, so the label fits without moving a single cell.

```cpp
title_.setBounds(labelColumn.withHeight(patternRowHeight));      // on one line with the pattern label
patternLabel_.setBounds(stepsArea.withHeight(patternRowHeight)); // over the step numbers, ending with the grid
...
stepNumbers_.at(index).setBounds(lefts.at(index), patternRowHeight, widths.at(index),
                                 headerHeight - patternRowHeight);
```

## Notes

- The mockup puts the pattern label right of the step numbers, which would narrow the grid; it sits above them instead.
- `Pattern 1` and `1/16` are fixed text, as the project has one 16-step pattern.
- The two labels are children of the rack, so the child-count checks in the rack tests went up by two.
- Mull reported the two `patternLabel_.setText(patternText(...))` lines as surviving: it removed the temporary string's destructor, not the call. Naming the text first, as in `MixerView`, leaves only the call to remove.
