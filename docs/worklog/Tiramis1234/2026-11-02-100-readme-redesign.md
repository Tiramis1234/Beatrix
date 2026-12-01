# docs: redesign the readme

- **Date:** 2026-11-02
- **Author:** @Tiramis1234
- **Issue:** #100
- **PR:** #101

## What was done

- Rewrote the README: logo banner, CI and stack badges, a mockup preview, a done/planned feature table condensed from `docs/status.md`, the module diagram and a quick start.
- Added the banner image to `docs/ui/`.

## Interesting code

`README.md` — the module dependency direction as a Mermaid diagram that GitHub renders.

````md
## Architecture

```mermaid
flowchart LR
    app --> engine --> model
```

- **`app`**: the JUCE GUI (`beatrix_gui` library) and the executable.
- **`engine`**: step clock, instrument interface and rendering; runs without an audio device.
- **`model`**: project state such as tempo, patterns, channels and mixer tracks.
````
