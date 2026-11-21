# ADR-0036: Renaming channels in the rack

- **Status:** Accepted
- **Date:** 2026-11-21
- **Issue:** #44

## Context

`Channel::setName` already trims a name and rejects an empty one by returning `false` ([ADR-0020](0020-channel-instruments-and-naming.md)), and `ChannelRack::channelName(int)` exposes the name label for #44 ([ADR-0029](0029-channel-rack-step-grid.md)). The issue asks for in-place editing on a double-click in the rack, with the new name shown in the mixer strip too. [ADR-0027](0027-mixer-strips-in-the-gui.md) mentions an editable name inside `MixerStrip` for #44, but the acceptance criteria only ask for editing in the rack. `ProjectDocument::modify` notifies listeners only when the project changed, and `juce::Label::setText` closes an open editor.

## Decision

- The rack's name label is editable on a double-click only (`setEditable(false, true, false)`). Enter or losing focus confirms the edit, Escape discards it, like the tempo field in `TransportBar`.
- A confirmed edit is written through `ProjectDocument::modify` and `Channel::setName` in the private `ChannelRack::renameChannel`. The model trims the name. The mixer strip shows it through `MixerView`, which already refreshes on every project change; `MixerStrip` stays read-only.
- After the write the rack refreshes the row itself. A rejected (empty or blank) name changes nothing, so no listener runs and the label would otherwise keep the empty text; the refresh puts the kept name back.
- `ChannelRack::refreshRow` leaves the name label alone while it is being edited, so a project change from elsewhere does not throw away what the user is typing.
- No length limit, and two channels may share a name (ADR-0020).

## Alternatives Considered

- **Also edit the name in `MixerStrip`** — not required by the acceptance criteria and doubles the code and tests; the rack is the single place to rename for now.
- **Discard the edit when the editor loses focus** — differs from the tempo field and loses typing when the user clicks elsewhere.
- **Let `ProjectDocument` notify even when nothing changed** — changes a model contract other views rely on, to fix a view-only problem.

## Consequences

- Renaming needs no change to the model or to the public GUI contract; only a private method and a guard in `refreshRow` are added.
- Behaviour is covered by `tests/gui/RenameChannelTests.cpp` (double-click in place, name in rack and mixer, empty name rejected, editor kept open on a project change) and the existing `ChannelTests.cpp` unit tests for `setName`.
- A later issue that wants renaming in the mixer can reuse the same pattern in `MixerStrip`.
- Nothing else renames a channel today. Once something does (undo, opening a project with the same channel count), a rename from elsewhere while the editor is open is not shown: Escape leaves the label with the old text, and confirming writes the typed name over the new one. That issue can refresh the row when the editor closes (`Label::Listener::editorHidden`).
