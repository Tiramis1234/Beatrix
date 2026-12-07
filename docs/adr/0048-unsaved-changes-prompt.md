# ADR-0048: Unsaved changes prompt

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #116

## Context

Closing the window or opening another project (#46) dropped every unsaved edit without a word. #116 asks for a modified flag in `ProjectDocument`, a `*` in the window title while it is set, and a Save / Discard / Cancel prompt before closing or opening. Its contract has a synchronous prompt (`UnsavedChoice()`) and a synchronous save (`bool()`). JUCE's modal loops are off in this project (`JUCE_MODAL_LOOPS_PERMITTED` is not set), so a real `AlertWindow` only answers asynchronously, and saving an untitled project goes through the asynchronous Save As dialog (#45, `MainComponent::saveProject` returns `false` for it).

## Decision

- **The flag lives in the document.** `ProjectDocument::isModified()` is set by every `modify` that changes the project and cleared by `markSaved()` and by `replace`, which the app only uses for an opened or a new default project. Listeners get `modifiedChanged(bool)` when the flag flips; the method has an empty default, so existing listeners need no change.
- **The contract is asynchronous.** `UnsavedPrompt` takes a callback for the `UnsavedChoice`, and the save is an `UnsavedSave` that reports success through a callback. `confirmDiscardOrSave(document, prompt, save, proceed)` calls `proceed` at once for an unmodified project, after a successful save, or on Discard, and never on Cancel or a failed save. Nothing is blocked if the answer comes later. #116 blocks no issue, so the change is recorded in a comment on the issue and here.
- **Untitled projects save through Save As.** Save in the prompt runs `saveProjectAs` with a completion; closing or opening goes on once the chosen file is written, and a cancelled dialog or a failed write stops it with the project still modified.
- **Wiring.** `MainComponent::requestClose(close)` and `openProject()` ask through `confirmDiscardOrSave`. Without `setUnsavedPrompt` they go ahead, as before. `setTitleHandler` gets `windowTitle(isModified())` now and on every change, which ends with ` *` while modified. `Main.cpp` shows an asynchronous `AlertWindow` (Save, Discard, Cancel; Escape cancels), sets the window name from the handler, and sends the close button and the system's quit through `requestClose`.

## Alternatives Considered

- **Turn on modal loops** and keep the synchronous contract: simpler signatures, but it changes a project-wide JUCE setting, and JUCE discourages modal loops.
- **Stop closing after Save As** and let the user close again: less code, but closing an untitled project would take two attempts.
- **A separate modified-flag tracker** listening to the document: no model change, but every edit path would have to remember to mark it, and `replace` could not clear it.

## Consequences

- The window title shows `Beatrix <version> *` while there are unsaved changes; saving or opening a project removes the star.
- Tests inject the prompt and the save; no real dialog is opened. The `AlertWindow` and the quit wiring in `Main.cpp` are covered by a manual check only.
- Undo, if it comes, has to decide whether returning to the saved state clears the flag; today any change sets it.
