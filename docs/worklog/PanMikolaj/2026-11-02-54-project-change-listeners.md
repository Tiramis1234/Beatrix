# feat(model): notify listeners when the project changes

- **Date:** 2026-11-02
- **Author:** @PanMikolaj
- **Issue:** #54
- **PR:** #81

## What was done

- Added `ProjectDocument`: it holds the current `Project`, takes every edit through `modify` and `replace`, and notifies listeners through `juce::ListenerList`.
- Listeners are notified once after a change and not at all when nothing changed.
- The grid, the mixer and the engine can now follow every project change from one place.
- Recorded the model as copyable value types with one document in ADR-0015.

## Interesting code

`src/model/src/ProjectDocument.cpp` — `modify` edits a copy, so an edit that throws leaves the document unchanged, and `replace` skips the notification when the project is equal.

```cpp
void ProjectDocument::modify(const std::function<void(Project&)>& edit)
{
    // Edits a copy, so an edit that throws leaves the document unchanged.
    Project edited = current;
    edit(edited);
    replace(std::move(edited));
}

void ProjectDocument::replace(Project newProject)
{
    if (newProject == current)
    {
        return;
    }

    current = std::move(newProject);
    listeners.call([this](Listener& listener) { listener.projectChanged(current); });
}
```

## Notes

The one surviving mutant removes the destructor of a temporary on the exception path, so it can only leak memory; the owner confirmed this from the IR. `beatrix_tests` also had to be instrumented for coverage, because the linker kept uninstrumented copies of the inline `Project` functions.
