# chore(app): extract a gui library and gui test runner

- **Date:** 2026-10-27
- **Author:** @Tiramis1234
- **Issue:** #51
- **PR:** #63

## What was done

- Moved all GUI code into the `beatrix_gui` library; the `app` executable keeps only `Main.cpp`.
- Added `beatrix_gui_tests` with its own `main` that starts the JUCE GUI, and first tests for `MainComponent` (transport bar, channel rack and mixer placeholders).
- `scripts/test.sh` runs the GUI tests under `xvfb-run`. Decision in ADR-0011.

## Interesting code

`tests/gui/GuiTestMain.cpp` — the whole reason for a separate test executable.

```cpp
// Components need the JUCE message manager and desktop, so the GUI tests bring their own main.
int main(int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juce;
    return Catch::Session().run(argc, argv);
}
```
