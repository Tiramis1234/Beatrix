# ADR-0032: Playhead highlight in the channel rack

- **Status:** Accepted
- **Date:** 2026-11-16
- **Issue:** #35

## Context

The channel rack shows the 16-step pattern of every channel ([ADR-0029](0029-channel-rack-step-grid.md)), and the transport bar already knows which step is sounding through `Transport::playheadStep()` ([ADR-0019](0019-transport-interface-for-the-gui.md)). The user has to see at a glance which column is playing, and the [mockup](../ui/README.md#channel-rack) shows that column as a whole in its own colours: a brighter pink for an active step and a warm dark grey for an inactive one.

The playhead moves on the audio thread while the GUI runs on the message thread, and the [Real-Time Rules](../architecture.md#real-time-rules) forbid the callback from allocating, locking or doing I/O. Two colours are already part of the palette in the mockup, so the highlight must not invent new shades.

The issue's **Contract** only lists `ChannelRack(ProjectDocument&, Transport&)` and `highlightedStep()`; it does not say how a cell learns that it is in the playing column.

## Decision

- `ChannelRack` takes the `Transport` by reference and polls `Transport::playheadStep()` from a `juce::Timer` at 30 Hz (`startTimerHz(30)`), the same way `TransportBar` does. Nothing is posted from the audio thread. The timer also runs while the transport is stopped, and the constructor reads the playhead once before starting it, so `highlightedStep()` is right before the first tick.
- The highlight lives in `StepCell`: `setPlayhead(bool)` and `isPlayhead()`. `setPlayhead` repaints only when the flag changes and never writes the model, mirroring `setStepOn`. `ChannelRack` keeps the playing step in `highlightedStep_` and applies it in `refreshRow`, so a refreshed or rebuilt row shows the highlight too.
- A repaint touches only the cells of the column the playhead left and of the column it entered. An unchanged step returns early from `refreshPlayhead` and repaints nothing.
- The palette grows by two entries in `beatrix::colours`, taken from the mockup: `accentPlaying` (`0xfff7799f`) for an active step in the playing column and `linePlaying` (`0xff4a4642`) for an inactive one.
- The playing column overrides the groups-of-four alternation: inside it an inactive step is always `linePlaying`, outside it `line` and `panel` alternate as before. A hovered or pressed cell is 10% brighter on top of either colour.
- A playhead outside 0–15 (`-2`, `16`, `99`, …) means "nothing highlighted": `highlightedStep()` returns −1, no cell changes and there is no assert, because the engine may publish a stale index while a pattern is reset. Step numbers in the header are not highlighted.
- `MainComponent` passes its `EngineTransport` to the rack, so the GUI shows the playhead of the engine that actually sounds.

## Alternatives Considered

- **Post the playhead from the audio thread** — no polling lag, but posting messages allocates on the audio thread, which the Real-Time Rules forbid.
- **Highlight from `ChannelRack::paint`** — one overlay rectangle instead of per-cell state, but the cells are child components painted over the rack, so the rack cannot paint behind them, and the alternatives would have to punch holes in their own painting.
- **Repaint the whole grid on every tick** — simpler than tracking two columns, but it repaints 128 cells 30 times a second, which is pointless work and hides real model repaints from the tests.
- **Treat an out-of-range playhead as an assert** — it would crash the GUI for a state the engine can briefly produce, and the user would lose the session for a cosmetic problem.

## Consequences

- The `ChannelRack`/`StepCell` API grows beyond the issue's Contract with `StepCell::setPlayhead`/`isPlayhead` and the two palette entries. Issue #35 has `Blocks: None`, so nothing else depends on those names yet.
- The highlight lags the audio by up to one tick (about 33 ms), the same lag the transport bar's step counter has; it is invisible at 16th notes from 40 BPM up.
- Every tick reads `Transport::playheadStep()` once and returns early while the step has not moved. A tick that sees a new step sets one boolean per cell in every row through `StepCell::setPlayhead`, which repaints a cell only when its flag changes, so only the column the playhead left and the one it entered redraw.
- `StepCell` now carries two pieces of display state (step on, playhead) that both come from outside; the model stays the single source of truth for the step, the playhead for the transport.
