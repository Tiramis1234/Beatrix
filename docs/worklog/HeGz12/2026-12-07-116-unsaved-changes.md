# feat(app): mark unsaved changes and ask before closing

- **Date:** 2026-12-07
- **Author:** @HeGz12
- **Issue:** #116
- **PR:** to be added when the PR is opened

## What was done

- `ProjectDocument` tracks unsaved changes: `isModified()`, `markSaved()`, and `modifiedChanged(bool)` for listeners. An edit sets the flag; saving and opening or replacing the project clear it.
- The window title ends with ` *` while there are unsaved changes.
- Closing the window (close button, Alt+F4, system quit) and Ctrl+O ask Save / Discard / Cancel when the project is modified. Save on an untitled project goes through Save As and continues only after the file is written.
- `confirmDiscardOrSave` takes the prompt and the save as asynchronous callbacks, because JUCE's modal loops are off; the contract change is recorded in ADR-0048.

## Interesting code

`src/app/src/UnsavedChanges.cpp`: the whole decision, written so that the prompt and the save may answer after the function has returned.

```cpp
if (!document.isModified())
{
    proceed();
    return;
}

// The callbacks may run after this function has returned, so they keep copies.
const std::function<void(bool)> saved = [proceed](bool written)
{
    if (written)
    {
        proceed();
    }
};
const std::function<void(UnsavedChoice)> answer = [save, saved, proceed](UnsavedChoice choice)
{
    if (choice == UnsavedChoice::save)
    {
        save(saved);
    }
    else if (choice == UnsavedChoice::discard)
    {
        proceed();
    }
};
prompt(answer);
```

## Notes

Checked by hand in the running app: the star appears after an edit, Alt+F4 shows the prompt, Cancel keeps the window, Discard quits, and an unmodified project quits without asking.
