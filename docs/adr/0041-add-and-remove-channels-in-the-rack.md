# ADR-0041: Adding and removing channels in the rack

- **Status:** Accepted
- **Date:** 2026-11-30
- **Issue:** #117

## Context

`Project::addChannel` and `removeChannel` exist, and the rack, the mixer, `AudioHost` and `SampleManager` already follow a change of the channel count ([ADR-0027](0027-mixer-strips-in-the-gui.md), [ADR-0028](0028-audio-host.md), [ADR-0031](0031-default-project-and-sample-loading.md)). The user had no way to reach them: the project always had the eight channels of the default project. The issue asks for a button under the last row that adds a sampler channel and is disabled at eight channels, and a `Remove channel` item in the menu of the channel name that is disabled for the last channel. The contract fixes `ChannelRack::addChannelButton()` and `removeChannel(int)`.

## Decision

- The rack reserves a 28 px footer under the rows and puts the `+ Add channel` button in it, at the left of the label column. The footer stays when there are eight channels, so the rows do not jump when the button is disabled and the layout is the same at every channel count. The button writes `Project::addChannel` through `ProjectDocument::modify`; the rack enables it while the project has fewer than `Project::maxChannels` channels, on every project change.
- A right click on a channel name opens a `juce::PopupMenu` with one item, `Remove channel`. The name label is a `NameLabel` that reports the right click to the rack and leaves the double-click edit ([ADR-0036](0036-renaming-channels-in-the-rack.md)) as it was. The item is disabled while the rack has one row, and it calls `removeChannel(channel)` through a `SafePointer`, so a menu that outlives the rack does nothing.
- `removeChannel(int)` writes `Project::removeChannel` through the document. The model ignores an invalid index and the last channel, so the call changes nothing and notifies no one in those cases.
- `channelMenu(int)` builds the menu without showing it, so the GUI tests can read its items and call their actions; the real popup window opens only from the right click.
- The rest follows from the existing listeners: the mixer gets or loses a strip, `AudioHost` rebuilds the instruments of a changed channel count, and `SampleManager` loads the samples of the channels that moved.

## Alternatives Considered

- **Put the button in the header, next to the channel count in the mockup** — needs no footer, but the issue asks for a button under the last row.
- **Show the footer only below eight channels** — more room for the rows at eight, but the whole grid would jump by 28 px whenever the project reaches or leaves eight channels.
- **A `×` button on every row** — easier to find than a context menu, but it takes room from the label column and the issue asks for the menu.
- **Remove the channel from the instrument editor** — the editor already works per channel, but the user would first have to open it.

## Consequences

- At the minimum window size the rack is 307 px tall, so the rows are 29 px high and the step cells 13 px (they were 32 and 16 px). A taller window gives the rows more room as before.
- Removing a channel in the middle moves the channels after it up, so a channel keeps no identity of its own. Names, patterns, mixer values and samples move with the channel; an open instrument editor shows the channel that took its index ([ADR-0037](0037-instrument-editor-and-channel-preview.md)), and notes that were playing on the channels after it are cut when `AudioHost` rebuilds their instruments.
- There is no confirmation and no undo: a removed channel and its pattern are lost until the undo feature exists.
- A new channel is a sampler without a sample and with an empty pattern, so it is silent until the user loads a sample in its editor.
