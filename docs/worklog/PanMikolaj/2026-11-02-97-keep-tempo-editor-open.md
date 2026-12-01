# fix(app): keep the tempo editor open while the transport bar refreshes

- **Date:** 2026-11-02
- **Author:** @PanMikolaj
- **Issue:** #97
- **PR:** #99

## What was done

- Fixed a bug where a tempo could not be typed: the ~30 Hz refresh timer called `juce::Label::setText`, which closes an open editor and discards the typed text.
- `TransportBar::refresh` now skips the tempo label while its editor is open; the label catches up on the next refresh after the editor closes.
- Added GUI regression tests that failed before the fix, plus one test that changes to the tempo from outside the editor still show up.

## Interesting code

`src/app/src/TransportBar.cpp` — the whole fix is one guard.

```cpp
    // setText closes an open editor and discards what the user typed.
    if (!tempo_.isBeingEdited())
    {
        tempo_.setText(juce::String(document_.project().tempo(), 1), juce::dontSendNotification);
    }
```

## Notes

The tests confirm the edit with `Label::hideEditor(false)`, because the Return key goes through an asynchronous message in `TextEditor` and the GUI tests have no message loop. The coverage gate covers only `src/model` and `src/engine`, so this `src/app` change was checked by mutation testing (80%) and by hand in the running app.
