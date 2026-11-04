# ADR-0029: Channel rack step grid

- **Status:** Accepted
- **Date:** 2026-11-03
- **Issue:** #29

## Context

The channel rack is the part of the [UI mockup](../ui/README.md#channel-rack) where a user switches the 16 steps of each channel on and off. The model already owns the steps ([`Pattern`](../modules/model.md)) and publishes changes through `ProjectDocument`, as the mixer strips already rely on ([ADR-0027](0027-mixer-strips-in-the-gui.md)). The rack has to stay in sync with edits made anywhere — a click in the grid, opening a project later, adding or removing a channel — and it has to stay readable at the window's minimum size, where a row is only about 32 px tall.

## Decision

- We will add `ChannelRack` (the grid, one row per channel) and `StepCell` (one step of one channel) to `beatrix_gui`. The rack keeps its public contract `stepCell(channel, step)`, `instrumentTag(channel)` and `channelName(channel)`, so the follow-up issues extend the existing components.
- `StepCell` derives from `juce::Button` and paints itself in `paintButton`: `colours::accent` when the step is on, otherwise `colours::line` for steps 1–4 and 9–12 and `colours::panel` for 5–8 and 13–16. The alternation in groups of four keeps the beats of the bar visible without introducing a new colour.
- The model stays the single source of truth. A click calls `ProjectDocument::modify` and `Pattern::toggleStep`; the rack never changes a cell from the click handler itself. `ChannelRack` is the only `ProjectDocument::Listener` in the rack, refreshes every row on a change and rebuilds the rows when the channel count changes, then lays them out again. `StepCell::setStepOn` repaints only when the state changes and never writes the model, so a refresh cannot cause a write.
- The layout is proportional: 20 px side padding, a 250 px label column (number, name, tag), a 44 px header with the step numbers, and cells that share the width with 4 px gaps and 10 px before every fourth step. The row height follows from the rack height, so the grid also works when the window grows.
- Every fourth step number (1, 5, 9, 13) is bold and `colours::cream`, the rest plain and `colours::muted`. The step numbers and row numbers are `juce::Label`s labelled `stepNumber0`…`stepNumber15` and `channelNumber0`…`channelNumber7` for the tests.
- The instrument tag is a private `juce::Button` subclass in `ChannelRack.cpp` that draws the `SMP` / `SYN` box; `instrumentTag()` returns it as a `juce::Component&` because clicking it belongs to #43.
- Out of scope, because they have their own issues: the playhead highlight (#35), the instrument editor (#43), renaming a channel (#44), the "Channel rack" title, the right-hand pattern label and row selection.

## Alternatives Considered

- **A plain `juce::Component` for a cell with its own mouse handler** — less code in the click path, but then hit testing, accessibility and the click semantics would be reimplemented instead of using `juce::Button`.
- **Cells write the model and update themselves** — no listener needed, but a model change from elsewhere (opening a project, a future undo) would leave the grid stale, and a refresh would risk writing back.
- **One child component per row** — the row could paint its own background, but the mockup's row bands are not in scope and the cells still have to be individual buttons.
- **A fixed cell size with a horizontal scroll** — simpler layout maths, but the mockup's grid fills the rack width at every window size.

## Consequences

- #35 adds the playing step highlight inside `StepCell` and a timer or playhead source in the rack; #43 gives the tag an `onClick`; #44 makes the name label editable. None of them changes the contract.
- Rebuilding the rows on a channel count change drops references obtained before the change, so the tests read the cells again after such an edit.
- The layout keeps its numbers in `ChannelRack.cpp` and the tests pin the resulting pixel geometry, so a layout change is a deliberate test change.
- The rack paints no title, pattern label or selected row yet; those stay open outside #29.
