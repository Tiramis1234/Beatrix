# ADR-0054: Drop a sample file on a channel row

- **Status:** Accepted
- **Date:** 2026-12-08
- **Issue:** #114

## Context

Until now a user could load their own sound only through the sampler editor's **Load sample** dialog ([ADR-0037](0037-instrument-editor-and-channel-preview.md)). Dragging a file from the file manager onto a channel is the faster way most DAWs offer. `SampleManager` already loads a channel's sample whenever its `samplePath` changes ([ADR-0031](0031-default-project-and-sample-loading.md)), so the rack only has to write the model.

## Decision

- `ChannelRack` is a `juce::FileDragAndDropTarget`. `isInterestedInFileDrag` accepts exactly one file with the extension `.wav`, `.aiff`, `.aif` or `.flac`, in any letter case: the formats `SampleLoader` reads and the Load sample dialog offers.
- `filesDropped` finds the row under the point and, through `modifyChannel`, sets that channel's `SamplerParams::samplePath` to the file's full path, keeps its gain, switches it to the sampler and renames it to the file name without its extension (`Snare 02.wav` → "Snare 02"). The rename goes beyond the issue's acceptance criteria and was proposed to the owner in a comment on #114. A drop of several files, of another file type, or above or below the rows changes nothing.
- While a valid file is dragged over a row, `dropTargetChannel()` returns that row and `paint` fills the whole row with `accent` at 15 % alpha. Leaving the rack, dropping, and rebuilding the rows clear it (−1).
- The rack never opens the file. A file that cannot be read is reported by `SampleManager`'s load error handler, as with the dialog.
- GUI tests (`tests/gui/ChannelRackDropTests.cpp`) call `isInterestedInFileDrag`, `fileDragEnter`, `fileDragMove`, `fileDragExit` and `filesDropped` directly, without a real drag.

## Alternatives Considered

- **A drop target per row component** — every row would repeat the logic and the rack would still have to keep one highlight; the rack already knows the row geometry.
- **Checking the file's contents before accepting the drag** — reading a file during the drag would block the message thread; `SampleManager` already reports unreadable files.
- **Loading the first supported file of a multi-file drop** — which file goes where is ambiguous; spreading several files over channels can be a later issue.

## Consequences

- A channel's sound can be replaced in one gesture; the instrument editor and the mixer follow through the document.
- The drop replaces the channel's name, so a name the user typed is lost; undo is not available yet.
- The extension list lives in `ChannelRack.cpp` next to the one in the sampler editor's dialog; a new format must be added in both.
