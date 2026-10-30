# Module: `app`

- **CMake targets:** `gui` (static library, output name `beatrix_gui`, alias `beatrix::gui`) and `app` (executable `Beatrix`), both in `src/app/CMakeLists.txt`
- **Namespace / include path:** `beatrix`, `beatrix/gui/...`

## Purpose

The JUCE GUI: main window layout, look and feel, and the application entry point. It is a thin layer without business logic ([ADR-0011](../adr/0011-gui-library-and-gui-tests.md)). All components live in `beatrix_gui` so GUI tests can link them; the executable holds only `src/app/Main.cpp`.

## Public API

| Type / function                 | Header                                              | Does                                                                                                   |
| ------------------------------- | --------------------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| `beatrix::MainComponent`        | `src/app/include/beatrix/gui/MainComponent.h`       | Lays out transport bar, channel rack and mixer top to bottom; exposes them and its `boundsConstrainer()` |
| `beatrix::TransportBar`         | `src/app/include/beatrix/gui/TransportBar.h`        | Empty placeholder component                                                                            |
| `beatrix::ChannelRack`          | `src/app/include/beatrix/gui/ChannelRack.h`         | Empty placeholder component                                                                            |
| `beatrix::MixerView`            | `src/app/include/beatrix/gui/MixerView.h`           | Empty placeholder component                                                                            |
| `beatrix::BeatrixLookAndFeel`   | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Mockup colours and embedded fonts for every JUCE component                                             |
| `beatrix::colours::*`           | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Palette: `graphite`, `panel`, `line`, `cream`, `muted`, `accent`                                       |

Layout rules in `MainComponent` (from the [UI mockup](../ui/README.md#main-window)):

- the transport bar is `transportBarHeight` (72 px) tall;
- the channel rack and the mixer share the rest of the height at 450:380;
- the window cannot be smaller than `minimumWidth` × `minimumHeight` (1024 × 640).

`BeatrixLookAndFeel` loads Space Grotesk (UI) and JetBrains Mono (monospaced) from binary data built from `assets/fonts/` ([ADR-0013](../adr/0013-embedded-fonts-and-look-and-feel.md)). JUCE's default sans-serif and monospaced placeholder names also resolve to these faces, so the UI never depends on fonts installed on the machine.

`Main.cpp` defines `beatrix::Application` and `beatrix::MainWindow`. On start it:

1. installs the look and feel as the default;
2. opens a resizable window titled `windowTitle()` and constrained by `MainComponent`.

On shutdown it releases the window first and the look and feel last.

## Dependencies

| Depends on                       | Why                                                        |
| -------------------------------- | ---------------------------------------------------------- |
| `beatrix::engine`, `beatrix::model` | Window title and product info; later the project and audio |
| `beatrix_binary_data` (private)  | Embedded font files (`juce_add_binary_data`)               |

Used by: the `app` executable and `beatrix_gui_tests`.

## Threading and real-time rules

Message thread only. Per the [Real-Time Rules](../architecture.md#real-time-rules), the GUI will send changes to the engine through a lock-free FIFO or snapshots and poll meters and the playhead at about 30 Hz.

## Tests

| Test file                                   | Covers                                                                                              |
| ------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| `tests/gui/MainComponentLayoutTests.cpp`    | Stacking order, 450:380 proportions on resize, minimum window size, embedded UI and mono fonts, mockup colours |

GUI tests run in `beatrix_gui_tests`, whose own `main` (`tests/gui/GuiTestMain.cpp`) initialises the JUCE GUI; on headless Linux they need `xvfb-run`. `src/app` is excluded from the coverage gate.

## Status and open issues

Implemented: main window layout (#28), look and feel and embedded fonts (#70), GUI library and test runner (#51). The three areas are still empty. Planned:

- #29 – channel rack step grid
- #31 – play, stop and tempo controls
- #35 – highlight the playing step
- #36 – audio settings dialog
- #43, #44 – instrument editor, renaming channels
- #60 – play the engine through the audio device
- #61, #40 – mixer strips, peak meters and clip indicator
