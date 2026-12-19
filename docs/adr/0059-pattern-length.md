# ADR-0059: Pattern length of 16, 24, 32 or 64 steps

- **Status:** Accepted
- **Date:** 2026-12-19
- **Issue:** #172

## Context

Every pattern had 16 steps, one bar of 4/4 in 1/16 notes (`stepsPerPattern`), and the constant was used by the model, the `.btx` file, the step clock, the WAV export and the channel rack. The issue lets the user make longer patterns: 16, 24, 32 or 64 steps. It touches the format of saved files ([ADR-0045](0045-btx-project-format.md)), whose rules require a version bump and a migration ([ADR-0047](0047-opening-btx-projects.md)), and the width of the grid, which no longer fits the window.

## Decision

**Model**

- `Project::stepCount()` (default `Project::defaultStepCount` = 16) and `setStepCount(int)`, which returns `false` and changes nothing for a value that is not in `Project::allowedStepCounts` {16, 24, 32, 64}. The step count belongs to the project, so every channel has the same length and the pattern label and the engine read one value.
- `Pattern` always stores `maxStepsPerPattern` = 64 steps. A shorter step count only hides the steps beyond it: they are kept, but not played, shown or counted, so going 64 → 16 → 64 loses nothing. `stepsPerPattern` is gone.

**File format**

- `projectFormatVersion` is 2. A version 2 file has `"stepCount"` (one of the allowed values; anything else, or a non-integer, fails to load with the path `stepCount`) and exactly 64 booleans in every `"steps"` array, hidden steps included.
- A version 1 file has no `"stepCount"` and exactly 16 steps per channel; it loads as a 16 step project. Saving it writes version 2. Versions below 1 are unknown and versions above 2 are "saved by a newer Beatrix", as before. `"pitch"` ([ADR-0056](0056-sampler-pitch.md)) stays as it was: optional, 0 when missing.
- `tests/regression/fixtures/format-v1.btx` keeps loading, and `format-v2.btx` (32 steps, hidden steps, a pitch) pins version 2.

**Engine**

- `StepClock::setStepCount(int)`; the clock wraps at that count. The count applies from the next step: a clock whose next step is past the new end starts the loop again at step 0, so a shortened pattern never plays a hidden step. `Engine` passes the snapshot's step count to the clock at the start of every block, so a change while playing is picked up like a tempo change.
- `maxStepEventsPerBlock` = 16 replaces `stepsPerPattern` as the size of the event buffer: a block never starts more steps than that, whatever the pattern length.
- `WavExporter` renders `loops × stepCount` steps; the tail is unchanged.

**GUI**

- The channel rack header has a Steps selector, a `juce::ComboBox` with the ID `stepCount`, under the title (items "16 steps" to "64 steps", item ID = the count). Choosing one writes `Project::setStepCount` through the document; the selector follows the document otherwise.
- The rows hold one cell per step of the count. The rack rebuilds its rows and step numbers when the channel count or the step count changes.
- A column is never narrower than 32 px. The grid shares the width as before while the columns fit (16 steps at the main window's minimum width: 41 px, so nothing changes by default), and otherwise the rows viewport gets a horizontal scrollbar. The vertical size of the rows is then calculated without the scrollbar's 10 px, so the horizontal scrollbar never causes a vertical one.
- The step numbers, which stay in the header while the rows scroll vertically, sit in a strip (`stepNumbers`) that clips them; they follow the horizontal scrolling of the viewport and stay over their columns.
- The step counter in the transport bar shows `NN / <step count>`; the playhead highlight ignores steps outside the count.

## Alternatives Considered

- **A step count per channel (polymetre)** — more musical freedom, but every part (clock, export, loop length) would need a least common multiple, and the issue asks for one length.
- **Free step counts from 1 to 64** — odd lengths do not fit groups of four, and the selector would need a number field; four fixed lengths cover bars of 1, 1.5, 2 and 4.
- **Truncating the patterns when they get shorter** — loses the user's work when the length is changed by accident. Keeping the steps costs 64 bits per channel in the file.
- **Saving only `stepCount` steps** — a smaller file, but shortening and saving would lose the hidden steps.
- **Pinning the label column while the columns scroll** — better when the names matter, but it needs the labels to counter-scroll and an opaque backdrop for the cells to slide under; left for later.

## Consequences

- `.btx` files are larger by 8 × 48 booleans in the default project; a version 1 file can still be opened by this Beatrix, but a version 2 file is rejected by older ones with the message for a newer format.
- When the columns scroll sideways, the channel names, instrument tags and the Add channel button scroll with them; the title, the Steps selector and the step numbers stay in the header.
- Every future feature that reads a pattern uses `Project::stepCount()`, never the 64 of the storage.
