# ADR-0060: Undo history as snapshots of the project

- **Status:** Accepted
- **Date:** 2026-12-22
- **Issue:** #165

## Context

Every edit goes through `ProjectDocument::modify` ([ADR-0015](0015-value-type-model-and-project-document.md)) and could not be taken back. #165 asks for undo and redo in the model; the menu items and shortcuts come with #167. A slider drag sends many small edits that the user sees as one. [ADR-0049](0049-unsaved-changes-prompt.md) left open whether going back to the saved state clears the modified flag.

## Decision

- **Snapshots.** `ProjectDocument` keeps two stacks of whole `Project` values, one to undo and one to redo. A step is the project from before an edit. An edit that changes nothing adds no step.
- **Limit.** At most `maxUndoSteps` = 100 steps are kept; the oldest is dropped. A new step clears the redo stack.
- **Transactions.** `beginTransaction()` and `endTransaction()` group edits. Edits inside still change the project and notify at once, but only the outermost `endTransaction()` adds a step, and only if the project differs from the one before the transaction. A transaction without a net change keeps the redo stack. Transactions nest.
- **No undo during a transaction.** While one is open, `canUndo()` and `canRedo()` are `false` and `undo()` and `redo()` change nothing, so Ctrl+Z during a drag cannot break the step.
- **Replace.** `replace()` clears both stacks, also for an equal project, and closes any open transaction. An `endTransaction()` without an open transaction is ignored. Otherwise a control destroyed in the middle of a drag, for example by opening a project, could block undo for good.
- **Modified flag.** The document keeps a copy of the last saved project, set at construction, by `markSaved()` and by `replace()`. After `undo()` and `redo()` the flag is `current != saved`. `modify()` still sets the flag for every real change, even one that returns to the saved project.
- **Order.** The history is updated before listeners are notified, so a listener that asks `canUndo()` sees the new state.

## Alternatives Considered

- **`juce::UndoManager`** — works with actions that know how to undo themselves and groups them in its own transactions. Every edit would have to become such an action, while `modify` takes any function.
- **Command objects with an inverse per edit** — less memory, but every new kind of edit needs its own inverse, and a wrong one corrupts the project silently.

## Consequences

- Every kind of edit can be undone with no extra code, also future ones, if the new field takes part in `Project::operator==`.
- Memory grows with up to 100 copies of the project plus the saved one. This is small today; anything large must not be stored by value in `Project`.
- Listeners get `projectChanged` for an undo or redo like for any other change. The end of a transaction sends no notification, so a UI must not cache `canUndo()` from the last one.
