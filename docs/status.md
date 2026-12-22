# Implementation Status

- **Last updated:** 2026-12-22

What is implemented today compared with the MVP scope in [architecture.md](architecture.md#mvp-scope). Statuses come from the code on `main` and the [project board](https://github.com/users/Tiramis1234/projects/2).

## Features

| Area        | Feature                                         | Status   | Issue / PR      | Notes                                                       |
| ----------- | ----------------------------------------------- | -------- | --------------- | ----------------------------------------------------------- |
| Model       | Tempo and patterns, up to 8 channels            | Done     | #53             | `Project`, `Channel`, `Pattern`, see [model](modules/model.md) |
| Model       | Project data model                              | Planned  | #27             |                                                             |
| Model       | Change notifications                            | Done     | #54             | `ProjectDocument`, [ADR-0015](adr/0015-value-type-model-and-project-document.md) |
| Model       | Channel names, instruments and parameters       | Done     | #55             | `Channel`, `InstrumentParams`, [ADR-0020](adr/0020-channel-instruments-and-naming.md) |
| Model       | Mixer track state                               | Done     | #56             | `MixerTrack`, [ADR-0021](adr/0021-mixer-track-state.md)     |
| Model       | Undo and redo                                   | Done     | #165            | `ProjectDocument`, 100 steps and transactions, see [model](modules/model.md) and [ADR-0060](adr/0060-undo-history.md); the menu items and shortcuts come with #167 |
| Model       | Save `.btx` projects                            | Done     | #45             | `saveProjectJson`, Ctrl+S and Ctrl+Shift+S, see [model](modules/model.md), [app](modules/app.md) and [ADR-0045](adr/0045-btx-project-format.md) |
| Model       | Open `.btx` projects                            | Done     | #46             | `loadProjectJson`, Ctrl+O, see [model](modules/model.md), [app](modules/app.md) and [ADR-0047](adr/0047-opening-btx-projects.md) |
| Engine      | Sample-accurate step clock                      | Done     | #30             | `StepClock`, see [engine](modules/engine.md) and [ADR-0017](adr/0017-sample-accurate-step-clock.md) |
| Engine      | Instrument interface and engine render         | Done     | #57             | `Instrument`, `Engine`, see [engine](modules/engine.md) and [ADR-0023](adr/0023-instrument-interface.md) |
| Engine      | Lock-free project snapshots                     | Done     | #59             | `RealtimeSnapshot`, `EngineBridge`, see [engine](modules/engine.md) and [ADR-0024](adr/0024-realtime-snapshot-handoff.md); the audio host publishes through it |
| Engine      | Sampler: load files                             | Done     | #32             | `SampleLoader`, see [engine](modules/engine.md) and [ADR-0030](adr/0030-sample-loader.md); called by the app's `SampleManager` (#34) |
| Engine      | Sampler: play one-shots                         | Done     | #58             | `SamplerInstrument`, `createInstrument`, see [engine](modules/engine.md) and [ADR-0026](adr/0026-sampler-instrument.md); plays the shipped kit (#34) |
| Engine      | Sampler: pitch ±24 semitones                    | Done     | #179            | `SamplerParams::pitchSemitones`, `"pitch"` in `.btx`, resampled in `SamplerInstrument`, the Pitch card in `SamplerEditor`, see [ADR-0056](adr/0056-sampler-pitch.md) |
| Engine      | Synth: oscillator                               | Done     | #41             | `SynthInstrument`, polyBLEP on saw and square, see [engine](modules/engine.md) and [ADR-0038](adr/0038-synth-oscillator.md) |
| Engine      | Synth: envelope, filter                         | Done     | #42             | ADSR, low-pass SVF, 5 ms declick, `Instrument::reset` on stop, see [engine](modules/engine.md) and [ADR-0049](adr/0049-synth-envelope-filter-and-instrument-reset.md) |
| Engine      | Channel and master volume                       | Done     | #37             | `MixerTrackProcessor`, smoothed over 20 ms, see [engine](modules/engine.md) and [ADR-0025](adr/0025-track-and-master-volume.md) |
| Engine      | Mute, solo                                      | Done     | #39             | `isAudible`, faded over 20 ms, see [engine](modules/engine.md) and [ADR-0034](adr/0034-mute-and-solo-in-the-engine.md) |
| Engine      | Pan                                             | Done     | #38             | Constant-power, smoothed over 20 ms; not on the master, see [ADR-0035](adr/0035-constant-power-pan.md) |
| Engine      | Per-track effect chain slot                     | Done     | #119            | `Effect`, `EffectChain` in every `MixerTrackProcessor`, empty in the MVP, see [engine](modules/engine.md) and [ADR-0050](adr/0050-per-track-effect-chain-slot.md) |
| Engine      | WAV export                                      | Done     | #47             | `WavExporter`, Export WAV dialog, see [engine](modules/engine.md), [app](modules/app.md) and [ADR-0043](adr/0043-offline-wav-export.md) |
| GUI         | Main window layout, minimum size                | Done     | #28, #70        | Transport bar, channel rack and mixer fill the window, see [app](modules/app.md) |
| GUI         | Look and feel, embedded fonts                   | Done     | #70             | [ADR-0013](adr/0013-embedded-fonts-and-look-and-feel.md)    |
| GUI         | Channel rack step grid                          | Done     | #29             | `ChannelRack`, `StepCell`, see [app](modules/app.md) and [ADR-0029](adr/0029-channel-rack-step-grid.md) |
| GUI         | Channel rack: playing step highlight            | Done     | #35             | The playing column in `accentPlaying` / `linePlaying`, [ADR-0032](adr/0032-playhead-highlight-in-the-channel-rack.md) |
| GUI         | Play, stop and tempo controls                   | Done     | #31, #176       | `TransportBar` over `EngineTransport`, see [ADR-0019](adr/0019-transport-interface-for-the-gui.md) |
| GUI         | Mixer strips: volume, pan, mute, solo           | Done     | #61             | `MixerView`, `MixerStrip`; the engine applies the volume (#37), mute and solo (#39) and pan (#38), see [ADR-0027](adr/0027-mixer-strips-in-the-gui.md) |
| GUI         | Mixer peak meters, clip indicator               | Done     | #40             | `PeakMeter`, `LevelMeter`, `LevelMonitor`; every strip and the transport bar show a stereo meter, the master has a clip lamp, see [ADR-0040](adr/0040-peak-meters-and-clip-indicator.md) |
| GUI         | Instrument editor, channel preview              | Done     | #43             | `InstrumentEditor`, `SamplerEditor`, `SynthEditor`, `Engine::previewChannel`, see [app](modules/app.md) and [ADR-0037](adr/0037-instrument-editor-and-channel-preview.md) |
| GUI         | Clear a channel's steps                         | Done     | #112            | `Clear steps` in the menu of a channel name, `Pattern::clear`, see [ADR-0048](adr/0048-clear-a-channels-steps.md) |
| GUI         | Drop a sample file on a channel row             | Done     | #114            | `ChannelRack` as a `FileDragAndDropTarget`; sets the sample path, the sampler and the name, see [ADR-0054](adr/0054-drop-a-sample-on-a-channel-row.md) |
| GUI         | Rename channels                                 | Done     | #44             | Double-click the name in `ChannelRack`, see [ADR-0036](adr/0036-renaming-channels-in-the-rack.md) |
| GUI         | Pattern length of 16, 24, 32 or 64 steps         | Done     | #172            | `Project::stepCount()`, `.btx` v2, `StepClock::setStepCount`, the Steps selector, see [model](modules/model.md) and [ADR-0059](adr/0059-pattern-length.md) |
| GUI         | Scroll the channel rack                         | Done     | #171            | `ChannelRack::rowsViewport()`, rows keep 28 px and scroll, see [app](modules/app.md) and [ADR-0057](adr/0057-scroll-the-channel-rack.md) |
| GUI         | Add and remove channels                         | Done     | #117            | `+ Add channel` under the last row, `Remove channel` in the menu of a channel name, see [app](modules/app.md) and [ADR-0041](adr/0041-add-and-remove-channels-in-the-rack.md) |
| GUI         | Playback through the audio device               | Done     | #60             | `AudioHost`, `EngineTransport`, see [app](modules/app.md) and [ADR-0028](adr/0028-audio-host.md) |
| GUI         | Audio settings dialog                           | Done     | #36             | `AudioSettingsStore`, `showAudioSettingsDialog`, stored in user settings, see [app](modules/app.md) and [ADR-0033](adr/0033-audio-settings-in-user-settings.md) |
| GUI         | Menu bar with the file commands                 | Done     | #166            | File: New, Open, Save, Save As, Export WAV, Audio settings, Quit; one `ApplicationCommandManager`, shortcuts in every window, see [app](modules/app.md) and [ADR-0058](adr/0058-menu-bar-and-command-manager.md) |
| GUI         | Remember the window size and position          | Done     | #118            | `restoreWindowState`, stored in user settings, see [app](modules/app.md) and [ADR-0046](adr/0046-remember-the-window-state.md) |
| Assets      | CC0 drum kit, default project                   | Done     | #34             | `assets/samples/`, `createDefaultProject`, `SampleManager`, see [ADR-0031](adr/0031-default-project-and-sample-loading.md) |

## Infrastructure

| Item                                         | Status   | Issue / PR      | Notes                                                       |
| -------------------------------------------- | -------- | --------------- | ----------------------------------------------------------- |
| CMake, JUCE, Catch2 skeleton                 | Done     | #25             | [ADR-0010](adr/0010-cmake-juce-catch2-build-stack.md)       |
| CI on Linux and Windows, mutation            | Done     | #26             | [ADR-0012](adr/0012-ci-workflow.md)                         |
| GUI library and GUI test runner              | Done     | #51             | [ADR-0011](adr/0011-gui-library-and-gui-tests.md)           |
| Workflow rules, hooks, PR script             | Done     | #7, #9, #15, #52 | ADR-0005 to ADR-0008                                       |
| Agent roles (PM, Programmer, Quality gate, Technical writer) | Done | #72, #74 | [ADR-0014](adr/0014-tool-agnostic-agent-roles.md)  |
| Real-time allocation tests                   | Done     | #120            | `beatrix_realtime_tests`, `RealtimeGuard`, see [testing](guides/testing.md) and [ADR-0052](adr/0052-realtime-allocation-tests.md) |
| E2E golden WAV render test                   | Done     | #48             | `tests/e2e/GoldenRenderTests.cpp`, `scripts/render-golden.sh`, see [testing](guides/testing.md) and [ADR-0053](adr/0053-golden-wav-render-test.md) |

## Known gaps

- [architecture.md](architecture.md) describes the MVP target; most of it is planned (see the tables above).
- The channel rack shows the grid and highlights the playing column, and renames channels on a double-click, takes a sample file dropped on a row and opens the instrument editor from the `SMP` / `SYN` tag; the transport bar has play, stop, tempo, the master meter and the project file name in grey monospace at its left edge (`untitled.btx` until the first save, with the file's full path as the tooltip).
- The Edit, View and Help menus are empty until #167, #168, #169 and #174 add their items.
- Samples are not reloaded when the audio device changes its sample rate. No issue yet.
- The synth view of the instrument editor edits the envelope, cutoff and resonance, but the synth does not apply them yet; it plays its waveform, note and gain.
- `tests/regression/` has no tests yet; no bugs with regression tests have been fixed in `model` or `engine`.
