# ADR-0047: Clearing a channel's steps from the channel menu

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #112

## Context

To empty a channel's pattern the user had to click every active step. The issue asks for one action: `Pattern::clear()` in the model and a `Clear steps` item in the menu that a right click on a channel name opens ([ADR-0041](0041-add-and-remove-channels-in-the-rack.md)). The contract fixes `Pattern::clear()` and `ChannelRack::clearChannelSteps(int)`, which ignores an invalid index.

## Decision

- `Pattern::clear()` turns all 16 steps off.
- `ChannelRack::clearChannelSteps(int)` checks the index against the project's channel count and writes `Pattern::clear` through `ProjectDocument::modify`. A channel with no steps on stays equal, so the document notifies no one; the rack does not compare the pattern itself.
- The channel menu gets `Clear steps` above `Remove channel`. It is always enabled, also for the last channel left and for an empty channel, where it changes nothing. Like `Remove channel` it calls the rack through a `SafePointer`, so a menu that outlives the rack does nothing.

## Alternatives Considered

- **Disable `Clear steps` for a channel with no steps on** — tells the user there is nothing to clear, but the menu would have to read the pattern when it opens, and the issue only asks that such a click changes nothing.
- **A `Project::clearChannel(int)` in the model** — would move the index check into the model, but the contract puts it in the rack, and `Project::channel` already exists for writes.
- **A clear button on every row** — one click less, but it takes room from the label column, which already holds the number, the name and the instrument tag.

## Consequences

- There is no confirmation and no undo: cleared steps are lost until the undo feature exists, as with a removed channel.
- The channel menu now has two items; later per-channel actions belong in the same menu.
