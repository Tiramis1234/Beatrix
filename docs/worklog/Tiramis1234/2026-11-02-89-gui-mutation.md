# test(app): add mutation testing for the gui

- **Date:** 2026-11-02
- **Author:** @Tiramis1234
- **Issue:** #89
- **PR:** #92

## What was done

- The `gui` library is now instrumented by Mull, and CI runs Mull a second time on `beatrix_gui_tests` under `xvfb-run`, with the same 80% threshold.
- A separate `mull-gui.yml` scores only `src/app`, so model and engine mutants do not lower the GUI score. Decision in ADR-0022.
- Added `MainComponentLayoutTests` to kill the surviving layout mutants.

## Interesting code

`mull-gui.yml` — the GUI run reports only GUI mutants, although its tests link model and engine.

```yaml
# Mull config for the beatrix_gui_tests run (ADR-0022): scores only src/app, although the tests link model and engine.
# CI adds gitDiffRef/gitProjectRoot to mutate only lines changed against main.
mutators:
  - cxx_all
includePaths:
  - '.*/src/app/.*'
timeout: 10000
```
