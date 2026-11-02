# ADR-0015: Value type model and ProjectDocument as the single edit entry point

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #54

## Context

The channel rack, the transport, the mixer, file open and save and the engine all read or change the same project. If each of them edited the model on its own, they could show different states. The audio thread also needs the project state, but it must not take locks or wait on the GUI (see [Real-Time Rules](../architecture.md#real-time-rules)).

`Pattern`, `Channel` and `Project` are already plain classes that can be copied and compared with `==` (#53).

## Decision

- We will keep the model as copyable, equality comparable value types with no listeners or GUI code inside them.
- We will make `beatrix::ProjectDocument` the single entry point for edits. It holds the current `Project`; changes go through `modify` or, for a whole project such as Open (#46), through `replace`.
- `modify` runs the edit on a copy. `replace` compares the new project with the current one, stores it and notifies listeners only if they differ. Each change notifies listeners once, after the document holds the new state.
- We will store listeners in a `juce::ListenerList`, so a listener can remove itself during the callback.
- `ProjectDocument` is used on the message thread only. The audio thread gets snapshots through #59. Undo and redo will later wrap `modify`.

## Alternatives Considered

- **`juce::ValueTree`** — has built-in listeners and undo, but its properties are untyped, so the model's invariants (tempo range, channel limits) would have to be enforced outside the data, and comparing and copying state for the audio thread would be harder.
- **Listeners on each model class** — allows finer notifications, but every class would need listener code, copies would be ambiguous about who is subscribed, and a single edit could send many notifications.

## Consequences

- Listeners get one signal per change and read what they need from the `Project`; they do not learn which part changed.
- Every `modify` copies the whole project. This is cheap today and only happens on user edits, but anything large added to the model should not be stored by value in `Project`.
- A no-op edit is detected automatically, so callers do not need to check for changes themselves. New model fields must take part in `operator==`, or changes to them will not notify anyone.
- An edit that throws leaves the document unchanged.
- Direct edits of a `Project` outside `ProjectDocument` are not visible to listeners; this is a convention, not something the compiler enforces.
