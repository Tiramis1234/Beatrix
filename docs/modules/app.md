# Module: `app`

- **CMake targets:** `gui` (static library, output name `beatrix_gui`, alias `beatrix::gui`) and `app` (executable `Beatrix`), both in `src/app/CMakeLists.txt`
- **Namespace / include path:** `beatrix`, `beatrix/gui/...`

## Purpose

The JUCE GUI: main window layout, look and feel, the transport bar, the channel rack, the mixer, the audio device host and its settings dialog, background sample loading, the instrument editor, and the application entry point. It is a thin layer without business logic ([ADR-0011](../adr/0011-gui-library-and-gui-tests.md)). All components live in `beatrix_gui` so GUI tests can link them; the executable holds only `src/app/Main.cpp`.

## Public API

| Type / function                 | Header                                              | Does                                                                                                   |
| ------------------------------- | --------------------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| `beatrix::MainComponent`        | `src/app/include/beatrix/gui/MainComponent.h`       | Owns the `ProjectDocument`, `AudioHost`, a file-reading `SampleLoader`, `SampleManager` and `EngineTransport`; lays out transport bar, channel rack and mixer top to bottom; owns the `InstrumentEditorWindows` the rack's tags open; exposes `document()`, `audioHost()`, `sampleManager()`, the areas, `instrumentEditors()` and `boundsConstrainer()` |
| `beatrix::AudioHost`            | `src/app/include/beatrix/gui/AudioHost.h`           | `AudioHost(ProjectDocument&)`: owns the engine and device manager; the callback renders the engine; `deviceManager()`, `engine()`, `sampleRate()`, `setSample(channel, buffer)` |
| `beatrix::AudioSettingsStore`   | `src/app/include/beatrix/gui/AudioSettings.h`       | `AudioSettingsStore(juce::PropertiesFile&)`: `save(deviceManager)` stores the device setup, `restore(deviceManager)` opens the stored output or the default one |
| `beatrix::showAudioSettingsDialog` | `src/app/include/beatrix/gui/AudioSettings.h`    | `showAudioSettingsDialog(deviceManager, store)`: modal "Audio settings" dialog with output device, sample rate and buffer size; saves every change to the store |
| `beatrix::SampleManager`        | `src/app/include/beatrix/gui/SampleManager.h`       | `SampleManager(ProjectDocument&, AudioHost&, SampleLoader&)`: loads a channel's sample in the background whenever its `samplePath` changes; `setLoadErrorHandler(handler)`, `finishPendingLoads()` |
| `beatrix::EngineTransport`      | `src/app/include/beatrix/gui/EngineTransport.h`     | `EngineTransport(Engine&)`: `Transport` over the engine (`play`/`stop`/`isPlaying`/`playheadStep`/`previewChannel`) |
| `beatrix::Transport`            | `src/app/include/beatrix/gui/Transport.h`           | Interface the GUI controls playback through: `play()`, `stop()`, `isPlaying()`, `playheadStep()` (−1 when stopped), `previewChannel(channel)` |
| `beatrix::TransportBar`         | `src/app/include/beatrix/gui/TransportBar.h`        | `TransportBar(ProjectDocument&, Transport&)`: Stop, Play, step counter, tempo controls and Audio settings; `setAudioSettingsHandler(handler)` |
| `beatrix::ChannelRack`          | `src/app/include/beatrix/gui/ChannelRack.h`         | `ChannelRack(ProjectDocument&, Transport&)`: one row per channel and 16 step cells, the playing column highlighted; `stepCell(channel, step)`, `instrumentTag(channel)`, `channelName(channel)`, `highlightedStep()` (−1 when nothing is highlighted), `setInstrumentTagHandler(handler)` |
| `beatrix::InstrumentEditor`     | `src/app/include/beatrix/gui/InstrumentEditor.h`    | `InstrumentEditor(ProjectDocument&, channelIndex, Transport& preview)`: header with the name and `Sampler` / `Synth`, above `SamplerEditor` or `SynthEditor`; `channelIndex()`, `setSampleSources(open, choose)` |
| `beatrix::InstrumentEditorWindows` | `src/app/include/beatrix/gui/InstrumentEditorWindows.h` | `InstrumentEditorWindows(ProjectDocument&, Transport&)`: one non-modal editor window per channel; `open(channel)`, `window(channel)` |
| `beatrix::SamplerEditor`, `beatrix::SampleWaveformView`, `beatrix::SampleChooser` | `src/app/include/beatrix/gui/SamplerEditor.h` | The sampler view: file name and format, Load sample, Preview, waveform with a time ruler, gain; `setSampleSources(open, choose)`, `refresh(channel)`. The view draws `peakBars` and repaints on `setPeaks(peaks)` |
| `beatrix::SynthEditor`, `beatrix::SynthWaveformView`, `beatrix::EnvelopeView` | `src/app/include/beatrix/gui/SynthEditor.h` | The synth view: waveform, note, Preview, waveform and envelope shapes, attack, decay, sustain, release, cutoff, resonance, gain; `refresh(channel)`. The views take `setWaveform(waveform)` / `setParams(params)` and give `shapeArea()` |
| `beatrix::ParameterCard`        | `src/app/include/beatrix/gui/ParameterCard.h`       | `ParameterCard(id, title, minimumText, maximumText)`: a panel with a slider, its value and range; `slider()`, `setValue(value)` (shows the value), `setOnChange(handler)` (called when the user moves the slider) |
| `beatrix::LabelStyle`, `applyLabelStyle`, `setComponentIds`, `paintPanel` | `src/app/include/beatrix/gui/EditorStyle.h` | Shared by the editors: a label's font, colour and alignment; component IDs from a list; a rounded panel with a `colours::line` outline |
| `beatrix::readSampleOverview`, `beatrix::sampleInfoText`, `beatrix::peakBars`, `beatrix::SampleOverview` | `src/app/include/beatrix/gui/SampleOverview.h` | `readSampleOverview(open, path, barCount)`: rate, channels, length and peak bars of a sample file; `sampleInfoText(overview)`: `44.1 kHz · mono · 0.42 s`; `peakBars(peaks, area, gap)`: the rectangles the waveform view fills |
| `beatrix::decibelText`, `durationText`, `percentText`, `frequencyText`, `noteName` | `src/app/include/beatrix/gui/ValueText.h` | How the GUI writes values: `-3.0 dB` (`-∞ dB` at `minGainDb`), `180 ms` / `1.50 s`, `60 %`, `440 Hz` / `2.4 kHz`, `C3` for MIDI 48 |
| `beatrix::waveformLevel`, `envelopePoints`, `mapToArea`, `waveformPoints`, `pathThrough` | `src/app/include/beatrix/gui/SynthShapes.h` | One cycle of a waveform at a phase, the five corners of the amp envelope, a 0..1 point placed in an area, four cycles of a waveform as points in an area, and a path through points, for the synth views |
| `beatrix::StepCell`             | `src/app/include/beatrix/gui/StepCell.h`            | One step of one channel: a toggle `juce::Button` that shows whether the step is on and whether it is in the playing column, has a unique accessible title and takes no keyboard focus; `setStepOn()`, `isStepOn()`, `setPlayhead()`, `isPlayhead()` |
| `beatrix::MixerView`            | `src/app/include/beatrix/gui/MixerView.h`           | `MixerView(ProjectDocument&)`: one `MixerStrip` per channel plus the master; `stripCount()`, `strip(index)` (master last) |
| `beatrix::MixerStrip`           | `src/app/include/beatrix/gui/MixerStrip.h`          | `MixerStrip(ProjectDocument&, channelIndex or masterIndex)`: name, pan, M, S and volume fader; `volumeFader()`, `panControl()`, `muteButton()`, `soloButton()` |
| `beatrix::BeatrixLookAndFeel`   | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Mockup colours and embedded fonts for every JUCE component                                             |
| `beatrix::colours::*`           | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Palette: `graphite`, `panel`, `line`, `cream`, `muted`, `accent`, `accentPlaying`, `linePlaying`       |

`MixerView` and `MixerStrip` ([ADR-0027](../adr/0027-mixer-strips-in-the-gui.md), mockup: [mixer](../ui/README.md#mixer)):

- The strips sit side by side in channel order with the master last; they are rebuilt when the channel count changes.
- The fader goes from −60 dB (shown as `-∞ dB`) to +6 dB and shows its value in dB; the pan control goes from −1 to +1; double-clicking either resets it to 0.
- Fader, pan, **M** and **S** write through `ProjectDocument::modify` (`Channel::setMixer`, `Project::setMaster`). `MixerView` listens to the document and refreshes the controls without writing back.
- The master strip shows only its name and fader; its pan, mute and solo are hidden because nothing reads them in the MVP ([ADR-0021](../adr/0021-mixer-track-state.md)).
- The strips change the model only. The engine already applies the volume (#37); pan, mute and solo follow in #38 and #39.

`ChannelRack` and `StepCell` ([ADR-0029](../adr/0029-channel-rack-step-grid.md), [ADR-0032](../adr/0032-playhead-highlight-in-the-channel-rack.md), mockup: [channel rack](../ui/README.md#channel-rack)):

- One row per channel with the channel number, its name and the `SMP` / `SYN` instrument tag, plus 16 step cells.
- The step numbers 1–16 sit in the header; every fourth (1, 5, 9, 13) is bold and `colours::cream`, the rest plain and `colours::muted`.
- Inactive cells alternate in groups of four between `colours::line` (steps 1–4 and 9–12) and `colours::panel` (5–8 and 13–16); an active step is `colours::accent`. A hovered or pressed cell is 10% brighter.
- While the transport runs, the playing column is highlighted as a whole: an active step is `colours::accentPlaying` and an inactive one `colours::linePlaying`, whatever its group of four; hover and press still brighten that colour. The rest of the grid keeps its colours. A 30 Hz timer polls `Transport::playheadStep()`, so the column follows the audio within one frame and disappears on stop; a playhead outside 0–15 (`-1` when stopped) highlights nothing. Only the cells of the column the playhead left and of the one it entered repaint.
- A click toggles the step through `ProjectDocument::modify` and `Pattern::toggleStep`. The cell only shows the model; `ChannelRack` listens to the document, refreshes the rows and rebuilds them when the channel count changes.
- The grid fills the width: 20 px side padding, a 250 px label column, a 44 px header with the numbers, 4 px between cells and 10 px before every fourth step. The columns share the width left for the cells, so their widths differ by at most one pixel and the last cell ends 20 px from the right edge; the step numbers use the same column positions. The row height follows from the rack height, so the grid also fits a resized window.
- A double-click on a channel name edits it in place; Enter or losing focus confirms and Escape discards. The name is written through `ProjectDocument::modify` and `Channel::setName`, which trims it; an empty or blank name is rejected and the label shows the old name again. The mixer strip shows the new name through `MixerView`. While the name is being edited, project changes from elsewhere leave the editor open ([ADR-0036](../adr/0036-renaming-channels-in-the-rack.md)).
- A click on a channel's `SMP` / `SYN` tag calls the handler set with `setInstrumentTagHandler(handler)` with the channel index; without one it does nothing. `MainComponent` sets it to open the channel's instrument editor.
- `stepCell(channel, step)`, `instrumentTag(channel)`, `channelName(channel)` and `highlightedStep()` expose the pieces for the GUI tests. The step-number and row-number labels have the component IDs `stepNumber0`–`stepNumber15` and `channelNumber0`–`channelNumber7`.

`InstrumentEditor`, `SamplerEditor`, `SynthEditor` and `InstrumentEditorWindows` ([ADR-0037](../adr/0037-instrument-editor-and-channel-preview.md), mockups: [instrument editors](../ui/README.md#instrument-editors)):

- Clicking a channel's tag in the rack opens a window titled with the channel name. Opening it again brings the same window to the front; its close button hides it; it is destroyed when the project no longer has its channel, and its title follows a rename. The window is not resizable and follows the editor's size: 920 × 500 for the sampler, 920 × 600 for the synth.
- The header shows the channel name, `Sampler` and `Synth` (the one of the channel's type is toggled on, and a click writes `Channel::setInstrument`) and the mockup's one-line description. Below it the editor shows the view of the channel's type.
- **Sampler:** the file name (full path in its tooltip; `No sample` without one), its format as `44.1 kHz · mono · 0.42 s`, **Load sample**, **Preview**, the waveform as 120 accent bars of the file's peaks with `0 ms` and its length under it, and **Gain** from `-∞` to +6 dB. Load sample asks the `SampleChooser` (by default a `juce::FileChooser` for WAV, AIFF and FLAC), which answers with the chosen path or with an empty one for a cancel, and writes a chosen path to `SamplerParams::samplePath`; `SampleManager` then loads the audio. The format and peaks come from `readSampleOverview` on the message thread whenever the path changes, through the editor's `StreamOpener` (by default the file at an absolute path). A choice that arrives after the editor is gone is dropped. Pitch is not shown (sprint 3).
- **Synth:** Sine, Saw, Square and Triangle (the selected one toggled on), **Note** with − / + by one semitone and its name (`C3` = MIDI 48), **Preview**, four cycles of the waveform, the shape of the amp envelope (attack, decay and release share three quarters of the width by length, sustain holds the last quarter), and the cards Attack (0–2 s), Decay and Release (0–5 s), Sustain (0–100 %), Cutoff (20 Hz–20 kHz, logarithmic), Resonance (0–1) and Gain (`-∞` to +6 dB). The ranges are those of `clamped(SynthParams)`. Double-clicking a slider resets it to the `SynthParams` default.
- **Preview** calls `Transport::previewChannel` with the editor's channel; `EngineTransport` passes it to `Engine::previewChannel`, which also plays while stopped. Synth channels have no instrument yet, so their preview is silent.
- Every control writes through `ProjectDocument::modify`. The editor listens to the document and refreshes every control without writing back; a channel the project no longer has is left as it was.
- The controls have component IDs for the GUI tests: `channelName`, `typeSampler`, `typeSynth`, `subtitle`, `samplerEditor`, `synthEditor`, `sampleFile`, `sampleInfo`, `loadSample`, `samplerPreview`, `sampleWaveform`, `rulerStart`, `rulerEnd`, `waveformSine`, `waveformSaw`, `waveformSquare`, `waveformTriangle`, `noteDown`, `note`, `noteUp`, `synthPreview`, `waveformView`, `envelopeView`, `noteCaption`, `envelopeCaption`, `filterCaption`, the views' `waveformViewCaption` and `envelopeViewCaption`, the stage names `stageAttack`, `stageDecay`, `stageSustain` and `stageRelease`, and for each card the slider (`samplerGain`, `attack`, `decay`, `sustain`, `release`, `cutoff`, `resonance`, `synthGain`), its value (the slider ID plus `Value`) and the card (plus `Card`).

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
- **Audio settings** on the right edge calls the handler set with `setAudioSettingsHandler`; without one it does nothing. `MainWindow` sets it to open the audio settings dialog.
- The controls have the component IDs `play`, `stop`, `stepCounter`, `tempo`, `tempoDown`, `tempoUp` and `audioSettings`, which the GUI tests use.

Audio settings ([ADR-0033](../adr/0033-audio-settings-in-user-settings.md)):

- The device setup lives in the user settings (`juce::PropertiesFile`, key `audioDeviceState`), never in the project. `MainWindow` keeps them in `Beatrix/Beatrix.settings` in the user's application data folder (`~/.config` on Linux, `%APPDATA%` on Windows).
- `restore` opens the stored output (stereo, no inputs) or, when nothing is stored or the stored device is gone, the default one. On Windows that is WASAPI shared mode; ASIO is off.
- The dialog (`juce::AudioDeviceSelectorComponent`) saves after every change while it is open. `MainWindow` deletes an open dialog before the device manager goes.

`AudioHost` ([ADR-0028](../adr/0028-audio-host.md)):

- The constructor does not open a device, so GUI tests stay headless. They drive `audioDeviceAboutToStart` and the callback with `tests/gui/support/FakeAudioDevice.h`.
- `audioDeviceAboutToStart` calls `Engine::prepare` with the device sample rate and block size and sizes a stereo output buffer. A later `aboutToStart` (device restart) prepares again.
- The callback renders one engine block and copies it to the device channels. Extra channels are cleared; a null channel pointer is skipped.
- Every channel gets `createInstrument` at construction. A type change rebuilds that channel; a channel-count change rebuilds all of them; mixer edits do not.
- `setSample(channel, buffer)` keeps the buffer for the channel; a sampler channel gets a new `SamplerInstrument` that plays it, and a sampler rebuilt later gets it again. `nullptr` leaves the sampler silent; an invalid index is ignored. `sampleRate()` is the rate of the last `aboutToStart` (44.1 kHz before one).
- The device manager is destroyed first so the callback cannot run after the engine is gone.

`SampleManager` ([ADR-0031](../adr/0031-default-project-and-sample-loading.md)):

- At construction and on every document change it compares each channel's `samplePath` with the last one it saw. A new path is loaded with `SampleLoader` on a one-thread `juce::ThreadPool` at `AudioHost::sampleRate()`; an empty path, also that of a removed channel, clears the sample at once.
- Results are applied on the message thread (`juce::AsyncUpdater`), and only while the path is still the channel's. A loaded buffer goes to `AudioHost::setSample`; a failed load clears the sample and calls the handler set with `setLoadErrorHandler(channel, message)`. `MainComponent` logs it as `Cannot load the sample of channel N: <message>`.
- `finishPendingLoads()` waits for the requested loads and applies them at once (the GUI tests have no message loop). The destructor drops loads that have not started and waits for the running one.
- Samples are not reloaded when the device restarts at another rate, e.g. after a change in the audio settings dialog. No issue yet.

`Main.cpp` defines `beatrix::Application` and `beatrix::MainWindow`. `MainComponent` owns the document, the audio host and the engine transport. On start the application:

1. installs the look and feel as the default;
2. opens a resizable window titled `windowTitle()` and constrained by `MainComponent`;
3. restores the stored audio device with `AudioSettingsStore::restore` (the default output on the first start) and sets the transport bar's Audio settings handler;
4. replaces the document with `createDefaultProject` over the `samples/` folder next to the binary, which the build copies from `assets/samples/`, so the kit loads at the device rate.

On shutdown it releases the window first (which closes an open audio settings dialog and then the device) and the look and feel last.

## Dependencies

| Depends on                       | Why                                                        |
| -------------------------------- | ---------------------------------------------------------- |
| `beatrix::engine`, `beatrix::model` | Window title and product info; `ProjectDocument` and `stepsPerPattern` for the transport bar; `SampleLoader` and `SamplerInstrument` for the samples; `createDefaultProject` in `Main.cpp` |
| `beatrix_binary_data` (private)  | Embedded font files (`juce_add_binary_data`)               |

Used by: the `app` executable and `beatrix_gui_tests`.

## Threading and real-time rules

`AudioHost::audioDeviceIOCallbackWithContext` and `Engine::render` run on the audio thread. `SampleManager` loads files on its own thread and hands the results back through a mutex-guarded queue. Everything else in this module runs on the message thread. Per the [Real-Time Rules](../architecture.md#real-time-rules), the callback does not lock, allocate or do I/O: it renders into the buffer sized in `aboutToStart` and copies it. `TransportBar` and `ChannelRack` poll `EngineTransport` at about 30 Hz.

## Tests

| Test file                                   | Covers                                                                                              |
| ------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| `tests/gui/MainComponentLayoutTests.cpp`    | Stacking order, 450:380 proportions on resize, minimum window size, embedded UI and mono fonts, bold and plain faces, unknown fonts, mockup colours |
| `tests/gui/TransportBarTests.cpp`           | Play and Stop drive the transport, Play is pink while playing, the counter follows the playhead, tempo −/+ by 0.1 BPM, typed tempo limited to 40–300 BPM, the Audio settings button calls its handler (uses `tests/gui/support/FakeTransport.h`) |
| `tests/gui/AudioSettingsTests.cpp`          | Nothing stored uses the default device, a saved setup is restored, the button opens the dialog, dialog changes go to the user settings and not to the project, a closed dialog stops saving (uses `tests/gui/support/FakeAudioDeviceType.h`) |
| `tests/gui/MixerViewTests.cpp`              | One strip per channel plus master, strip layout and painting, fader range and dB text, fader, pan, M and S write the model, model changes (also adding and removing channels) update the controls |
| `tests/gui/ChannelRackTests.cpp`            | One row per channel and 16 cells with the pinned grid geometry, the columns filling the rack width at 1024–1040, 1366 and 1920, row number, name and `SMP` / `SYN` tag and its text, bold every fourth step number, unique accessible titles and no keyboard focus, hover and press brightening, a click toggles the step and paints it pink, model changes (including channel 1 step 1) update the grid, also when a channel is removed, a rack with no room below the header keeps the cells unchanged, the playing column highlighted and following the playhead on a 30 Hz timer (`tests/gui/support/FakeTransport.h`), the highlight gone on stop, only the two changing columns repainted, the playhead read before the first tick, an out-of-range playhead highlighting nothing, the highlight surviving a channel count change, a tag click calling the handler with its channel |
| `tests/gui/AudioHostTests.cpp`              | Engine transport play/stop/playhead/preview, the device callback renders the engine, device restart prepares again, instrument type and channel-count rebuilds, mixer edits keep the instrument, `setSample` plays, clears and survives rebuilds, `sampleRate()` follows the device, Play on the main window starts the engine (uses `tests/gui/support/FakeAudioDevice.h`) |
| `tests/gui/InstrumentEditorTests.cpp`       | The editor shows the channel, its type, description and size; switching type, loading a sample (chosen, cancelled, after the editor is gone), gain, every synth parameter, waveform and note write the model; slider ranges, double-click values and the middle of each slider; fonts, colours and captions of every label; file name, format, ruler and waveform bars; new sources and only a new path read the file again; the default file opener, also for a relative path; Preview previews the channel; model changes refresh the controls and the views without writing back; a removed channel and its controls; layout without overlap and the pinned mockup layout; repaints; background, header line, panels and shapes painted |
| `tests/gui/InstrumentEditorWindowsTests.cpp` | Clicking a tag in the main window opens one editor window for that channel and a second click no other, the window fits the editor and follows a type change, opens in the middle of the screen, comes to the front when opened again, hides on close until it is opened again, follows renames (also of channel 1), is destroyed with its channel, and a missing channel opens nothing |
| `tests/gui/SampleOverviewTests.cpp`         | Rate, channels and length of a file, the loudest sample of each bar (also a positive maximum), bars without samples, empty path, missing and non-audio files, the format text, the bar rectangles |
| `tests/gui/ParameterCardTests.cpp`          | Card, slider and value IDs, title and range texts, label fonts, the slider style, the pinned layout, `setValue` without the handler, slider moves reported, a card without a handler, the panel |
| `tests/gui/EditorStyleTests.cpp`            | Bold and plain label styles, component IDs, the panel's fill, outline and rounded corners |
| `tests/gui/EditorValuesTests.cpp`           | Duration, percent, frequency and note texts; one cycle of each waveform; the envelope corners, also without any stage length; points mapped to an area; the waveform points; a path through points |
| `tests/gui/SampleManagerTests.cpp`          | A changed path loads the sample, a failed load is silent and reported, unchanged paths are not reloaded, empty and stale paths, the initial project, removed channels; the main window plays the shipped kit and logs a failed load |
| `tests/e2e/PlaybackRenderTests.cpp`         | Offline render of a known two-channel pattern: each in-memory sample starts at its step sample (`beatrix_e2e_tests`, CTest label `e2e`) |

GUI tests run in `beatrix_gui_tests`, whose own `main` (`tests/gui/GuiTestMain.cpp`) initialises the JUCE GUI; on headless Linux they need `xvfb-run`. On Linux the test main also creates the window manager atoms that JUCE windows need when no window manager runs, so the dialog tests can put a window on the desktop. `src/app` is excluded from the coverage gate, but the `gui` library is part of mutation testing, in its own run with `mull-gui.yml` (`beatrix_enable_mutation`, [ADR-0022](../adr/0022-mutation-testing-for-the-gui.md)); `Main.cpp` is not mutated.

## Status and open issues

Implemented: main window layout (#28), look and feel and embedded fonts (#70), GUI library and test runner (#51), play, stop and tempo controls (#31), channel rack step grid (#29), the playing step highlight (#35), mixer strips (#61), playback through the audio device (#60), the default project and background sample loading (#34), the audio settings dialog (#36), renaming channels (#44), the instrument editor and channel preview (#43). The rack has no title or pattern label yet; the mixer has no meters or "Mixer" title yet; the transport bar has no file name, meter or Export WAV yet (#45, #40, #47). Play starts the engine and the drum channels play the shipped kit; samples are not reloaded when the device rate changes. Planned:

- #40 – mixer peak meters and clip indicator
