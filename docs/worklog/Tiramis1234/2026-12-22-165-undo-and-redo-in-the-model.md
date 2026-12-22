# feat(model): undo and redo project edits

- **Date:** 2026-12-22
- **Author:** @Tiramis1234
- **Issue:** #165
- **PR:** #TBD

## What was done

- `ProjectDocument` has `undo()`, `redo()`, `canUndo()` and `canRedo()` over snapshots of the project, at most 100 steps.
- `beginTransaction()` and `endTransaction()` group many edits, such as a slider drag, into one step.
- Going back to the saved project clears the modified flag; `replace()` clears the history.
- ADR-0060, `docs/modules/model.md` and `docs/status.md`. The menu items and shortcuts come with #167.

## Interesting code

`src/model/src/ProjectDocument.cpp` — the end of a transaction: a surplus call is ignored, because `replace()` may have closed the transaction while a control still holds it, and a drag that ends where it began adds no step.

```cpp
void ProjectDocument::endTransaction()
{
    // A replace() may have closed the transaction already.
    if (transactionDepth == 0)
    {
        return;
    }
    --transactionDepth;
    if (transactionDepth == 0 && current != beforeTransaction)
    {
        addUndoStep(std::move(beforeTransaction));
    }
}
```
