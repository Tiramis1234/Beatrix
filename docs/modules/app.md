# Module: `app`

- **CMake targets:** `gui` (static library, output name `beatrix_gui`, alias `beatrix::gui`) and `app` (executable `Beatrix`), both in `src/app/CMakeLists.txt`
- **Namespace / include path:** `beatrix`, `beatrix/gui/...`

## Purpose

The JUCE GUI: main window layout, look and feel, the transport bar, and the application entry point. It is a thin layer without business logic ([ADR-0011](../adr/0011-gui-library-and-gui-tests.md)). All components live in `beatrix_gui` so GUI tests can link them; the executable holds only `src/app/Main.cpp`.

## Public API

| Type / function                 | Header                                              | Does                                                                                                   |
| ------------------------------- | --------------------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| `beatrix::MainComponent`        | `src/app/include/beatrix/gui/MainComponent.h`       | `MainComponent(ProjectDocument&, Transport&)`; lays out transport bar, channel rack and mixer top to bottom; exposes them and its `boundsConstrainer()` |
| `beatrix::Transport`            | `src/app/include/beatrix/gui/Transport.h`           | Interface the GUI controls playback through: `play()`, `stop()`, `isPlaying()`, `playheadStep()` (−1 when stopped) |
| `beatrix::TransportBar`         | `src/app/include/beatrix/gui/TransportBar.h`        | `TransportBar(ProjectDocument&, Transport&)`: Stop, Play, step counter and tempo controls              |
| `beatrix::ChannelRack`          | `src/app/include/beatrix/gui/ChannelRack.h`         | Empty placeholder component                                                                            |
| `beatrix::MixerView`            | `src/app/include/beatrix/gui/MixerView.h`           | `MixerView(ProjectDocument&)`: one `MixerStrip` per channel plus the master; `stripCount()`, `strip(index)` (master last) |
| `beatrix::MixerStrip`           | `src/app/include/beatrix/gui/MixerStrip.h`          | `MixerStrip(ProjectDocument&, channelIndex or masterIndex)`: name, pan, M, S and volume fader; `volumeFader()`, `panControl()`, `muteButton()`, `soloButton()` |
| `beatrix::BeatrixLookAndFeel`   | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Mockup colours and embedded fonts for every JUCE component                                             |
| `beatrix::colours::*`           | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Palette: `graphite`, `panel`, `line`, `cream`, `muted`, `accent`                                       |

`MixerView` and `MixerStrip` ([ADR-0027](../adr/0027-mixer-strips-in-the-gui.md), mockup: [mixer](../ui/README.md#mixer)):

- The strips sit side by side in channel order with the master last; they are rebuilt when the channel count changes.
- The fader goes from −60 dB (shown as `-∞ dB`) to +6 dB and shows its value in dB; the pan control goes from −1 to +1; double-clicking either resets it to 0.
- Fader, pan, **M** and **S** write through `ProjectDocument::modify` (`Channel::setMixer`, `Project::setMaster`). `MixerView` listens to the document and refreshes the controls without writing back.
- The master strip shows only its name and fader; its pan, mute and solo are hidden because nothing reads them in the MVP ([ADR-0021](../adr/0021-mixer-track-state.md)).
- The strips change the model only. The engine already applies the volume (#37); pan, mute and solo follow in #38 and #39.

Layout rules in `MainComponent` (from the [UI mockup](../ui/README.md#main-window)):

- the transport bar is `transportBarHeight` (72 px) tall;
- the channel rack and the mixer share the rest of the height at 450:380;
- the window cannot be smaller than `minimumWidth` × `minimumHeight` (1024 × 640).

`BeatrixLookAndFeel` loads Space Grotesk (UI) and JetBrains Mono (monospaced) from binary data built from `assets/fonts/` ([ADR-0013](../adr/0013-embedded-fonts-and-look-and-feel.md)). JUCE's default sans-serif and monospaced placeholder names also resolve to these faces, so the UI never depends on fonts installed on the machine.

`TransportBar` (mockup: [transport bar](../ui/README.md#transport-bar), [ADR-0019](../adr/0019-transport-interface-for-the-gui.md)):

- **Play** calls `Transport::play()`; the button is pink (`colours::accent`) while `isPlaying()`.
- **Stop** calls `Transport::stop()`; the counter returns to `01 / 16`.
- The step counter shows `playheadStep() + 1` as `NN / 16` (`01` when stopped). A 30 Hz timer polls the transport and refreshes the counter, Play and the tempo field.
- **−** / **+** change the tempo by 0.1 BPM; double-clicking the tempo field lets you type one. Both go through `ProjectDocument::modify`; `Project::setTempo` clamps to 40–300 BPM and rounds to 0.1 BPM. Text that is not a number is discarded.
- The controls have the component IDs `play`, `stop`, `stepCounter`, `tempo`, `tempoDown` and `tempoUp`, which the GUI tests use.

`Main.cpp` defines `beatrix::Application`, `beatrix::MainWindow` and `beatrix::IdleTransport`. The application owns the `ProjectDocument` and the transport; `IdleTransport` remembers play/stop and stays on step 1 without sound until #60 replaces it with `EngineTransport`. On start it:

1. installs the look and feel as the default;
2. opens a resizable window titled `windowTitle()` and constrained by `MainComponent`.

On shutdown it releases the window first and the look and feel last.

## Dependencies

| Depends on                       | Why                                                        |
| -------------------------------- | ---------------------------------------------------------- |
| `beatrix::engine`, `beatrix::model` | Window title and product info; `ProjectDocument` and `stepsPerPattern` for the transport bar |
| `beatrix_binary_data` (private)  | Embedded font files (`juce_add_binary_data`)               |

Used by: the `app` executable and `beatrix_gui_tests`.

## Threading and real-time rules

Message thread only. Per the [Real-Time Rules](../architecture.md#real-time-rules), the GUI sends changes to the engine through a lock-free FIFO or snapshots and polls meters and the playhead at about 30 Hz; `TransportBar` polls `Transport` that way.

## Tests

| Test file                                   | Covers                                                                                              |
| ------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| `tests/gui/MainComponentLayoutTests.cpp`    | Stacking order, 450:380 proportions on resize, minimum window size, embedded UI and mono fonts, bold and plain faces, unknown fonts, mockup colours |
| `tests/gui/TransportBarTests.cpp`           | Play and Stop drive the transport, Play is pink while playing, the counter follows the playhead, tempo −/+ by 0.1 BPM, typed tempo limited to 40–300 BPM (uses `tests/gui/support/FakeTransport.h`) |
| `tests/gui/MixerViewTests.cpp`              | One strip per channel plus master, strip layout and painting, fader range and dB text, fader, pan, M and S write the model, model changes (also adding and removing channels) update the controls |

GUI tests run in `beatrix_gui_tests`, whose own `main` (`tests/gui/GuiTestMain.cpp`) initialises the JUCE GUI; on headless Linux they need `xvfb-run`. `src/app` is excluded from the coverage gate, but the `gui` library is part of mutation testing, in its own run with `mull-gui.yml` (`beatrix_enable_mutation`, [ADR-0022](../adr/0022-mutation-testing-for-the-gui.md)); `Main.cpp` is not mutated.

## Status and open issues

Implemented: main window layout (#28), look and feel and embedded fonts (#70), GUI library and test runner (#51), play, stop and tempo controls (#31), mixer strips (#61). The channel rack is still empty; the mixer has no meters or "Mixer" title yet; the transport bar has no file name, meter, Audio settings or Export WAV yet (#45, #40, #36, #47). Planned:

- #29 – channel rack step grid
- #35 – highlight the playing step
- #36 – audio settings dialog
- #43, #44 – instrument editor, renaming channels
- #60 – play the engine through the audio device
- #40 – mixer peak meters and clip indicator
