# feat(app): remember the window size and position

- **Date:** 2026-12-07
- **Author:** @spyoox
- **Issue:** #118
- **PR:** #153

## What was done

- Added `WindowState.h` / `WindowState.cpp` with `loadWindowState`, `saveWindowState` and `restoreWindowState`.
- `MainWindow` restores the window where the user left it and saves it when the application ends; the state lives in the user settings file next to the audio device setup, never in a `.btx` project.
- A stored state below 1024 × 640 is enlarged to the minimum, and a missing or invalid state falls back to the centred default size.
- Added ADR-0046 and updated the app module doc and the status page.

## Interesting code

`src/app/src/WindowState.cpp` — JUCE parses and validates the state string, so the only logic of our own is the minimum size.

```cpp
bool restoreWindowState(juce::ResizableWindow& window, const juce::String& state, int minWidth, int minHeight)
{
    if (!window.restoreWindowStateFromString(state))
    {
        return false;
    }
    // A state saved by an older version or edited by hand may be smaller than the layout allows.
    window.setSize(std::max(window.getWidth(), minWidth), std::max(window.getHeight(), minHeight));
    return true;
}
```

## Notes

- The issue's contract had only `load` and `save`; the fallback and the minimum needed a testable function, so `restoreWindowState` was added and announced in a comment on the issue.
- A window that was never shown does not update its own state string, so the round-trip test stores an explicit state string instead of reading one from a window.
- `Main.cpp` has no unit test. I checked it by running the real app on Windows with a prepared settings file (restored, enlarged, saved on close, reopened in the same place).